#include "pointage.h"
#include "databasemanager.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDebug>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStyle>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

static QString s_erreurPointage;

static QSqlDatabase resolveDb(const QSqlDatabase &db)
{
    return db.isValid() ? db : DatabaseManager::database();
}

// =====================================================================
//  POINTAGEMODEL : formatage de l'historique des pointages
// =====================================================================
QVariant PointageModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    const int colonne = index.column();
    const QVariant brut = QSqlQueryModel::data(index, Qt::DisplayRole);

    if (role == Qt::DisplayRole) {
        if (colonne == 3)
            return Pointage::libelleSens(brut.toString());
        return brut;
    }

    if (colonne == 3 && role == Qt::ForegroundRole) {
        const QString sens = brut.toString().trimmed().toUpper();
        if (sens == QStringLiteral("ENTREE"))
            return QColor(QStringLiteral("#2E7D32"));
        if (sens == QStringLiteral("SORTIE"))
            return QColor(QStringLiteral("#1F4E79"));
    }

    if (colonne == 3 && role == Qt::FontRole) {
        QFont police;
        police.setBold(true);
        return police;
    }

    return QSqlQueryModel::data(index, role);
}

// =====================================================================
//  DECOUPAGE ET VALIDATION DES TRAMES SERIE
// =====================================================================
QStringList Pointage::decouperTrames(QByteArray &tampon)
{
    QStringList lignes;
    int pos = -1;
    while ((pos = tampon.indexOf('\n')) != -1) {
        QByteArray ligneBrute = tampon.left(pos);
        tampon.remove(0, pos + 1);
        QString ligne = QString::fromUtf8(ligneBrute).trimmed();
        if (!ligne.isEmpty())
            lignes.append(ligne);
    }
    return lignes;
}

bool Pointage::estTrameId(const QString &ligne)
{
    return ligne.trimmed().startsWith(QStringLiteral("ID:"));
}

bool Pointage::extraireCodeBadge(const QString &ligne, QString &codeOut)
{
    const QString propre = ligne.trimmed();
    if (!estTrameId(propre))
        return false;

    static const QRegularExpression re(QStringLiteral("^ID:([0-9]{1,6})$"));
    const QRegularExpressionMatch match = re.match(propre);
    if (!match.hasMatch())
        return false;

    codeOut = match.captured(1);
    return true;
}

// =====================================================================
//  REGLE D'ALTERNANCE ENTREE / SORTIE
// =====================================================================
QString Pointage::calculerProchainSens(const QString &dernierSensAujourdhui)
{
    const QString dernier = dernierSensAujourdhui.trimmed().toUpper();
    if (dernier.isEmpty() || dernier == QStringLiteral("SORTIE"))
        return QStringLiteral("ENTREE");
    return QStringLiteral("SORTIE");
}

QString Pointage::libelleSens(const QString &sens)
{
    const QString s = sens.trimmed().toUpper();
    if (s == QStringLiteral("ENTREE"))
        return QStringLiteral("ENTRÉE");
    if (s == QStringLiteral("SORTIE"))
        return QStringLiteral("SORTIE");
    return sens;
}

// =====================================================================
//  VERIFICATION DU SCHEMA ORACLE (compatible proprietaire & schema partage)
// =====================================================================
bool Pointage::schemaPret(QString *details, const QSqlDatabase &db)
{
    const QSqlDatabase conn = resolveDb(db);
    if (!conn.isValid() || !conn.isOpen()) {
        if (details)
            *details = QStringLiteral("Connexion à la base Oracle fermée. Connectez-vous depuis Paramètres.");
        return false;
    }

    QSqlQuery qCol(conn);
    if (!qCol.exec(QStringLiteral(
            "SELECT COUNT(*) FROM all_tab_columns "
            "WHERE owner = SYS_CONTEXT('USERENV', 'CURRENT_SCHEMA') "
            "AND table_name = 'PERSONNEL' "
            "AND column_name IN ('CODE_BADGE', 'DERNIER_POINTAGE', 'DERNIER_SENS')"))
        || !qCol.next()) {
        s_erreurPointage = qCol.lastError().text();
        if (details)
            *details = s_erreurPointage;
        return false;
    }
    if (qCol.value(0).toInt() < 3) {
        if (details)
            *details = QStringLiteral(
                "Colonnes manquantes sur PERSONNEL (CODE_BADGE, DERNIER_POINTAGE, DERNIER_SENS). "
                "Vérifiez que database (1).sql a bien été exécuté.");
        return false;
    }

    return true;
}

// =====================================================================
//  ENREGISTREMENT D'UN POINTAGE DANS ORACLE
// =====================================================================
bool Pointage::enregistrerPointage(const QString &codeBadge, PointageResultat &resultat, const QSqlDatabase &db)
{
    resultat = PointageResultat();
    const QString code = codeBadge.trimmed();
    resultat.codeBadge = code;

    static const QRegularExpression reCode(QStringLiteral("^[0-9]{1,6}$"));
    if (!reCode.match(code).hasMatch()) {
        resultat.statut = PointageResultat::TrameInvalide;
        resultat.messageErreur = QStringLiteral("ID invalide (1 à 6 chiffres requis).");
        return false;
    }

    const QSqlDatabase conn = resolveDb(db);
    if (!conn.isValid() || !conn.isOpen()) {
        resultat.statut = PointageResultat::ErreurBase;
        resultat.messageErreur = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    QSqlQuery qPers(conn);
    qPers.prepare(QStringLiteral(
        "SELECT id_personnel, nom, prenom, grade, poste, code_badge, "
        "       CASE WHEN TRUNC(dernier_pointage) = TRUNC(SYSDATE) "
        "            THEN dernier_sens ELSE NULL END "
        "FROM personnel WHERE TRIM(code_badge) = :code"));
    qPers.bindValue(QStringLiteral(":code"), code);

    if (!qPers.exec()) {
        s_erreurPointage = qPers.lastError().text();
        resultat.statut = PointageResultat::ErreurBase;
        resultat.messageErreur = s_erreurPointage;
        qDebug() << "Erreur recherche badge :" << s_erreurPointage;
        return false;
    }

    if (!qPers.next()) {
        resultat.statut = PointageResultat::IdInconnu;
        resultat.messageErreur = QStringLiteral("ID inconnu (%1)").arg(code);
        return false;
    }

    const int idPersonnel = qPers.value(0).toInt();
    const QString nom = qPers.value(1).toString();
    const QString prenom = qPers.value(2).toString();
    const QString grade = qPers.value(3).toString();
    const QString poste = qPers.value(4).toString();
    const QString badgeBase = qPers.value(5).toString().trimmed();
    const QString dernierSens = qPers.value(6).toString();

    const QString nouveauSens = calculerProchainSens(dernierSens);

    QSqlQuery qUpdate(conn);
    qUpdate.prepare(QStringLiteral(
        "UPDATE personnel "
        "SET dernier_pointage = SYSDATE, dernier_sens = :sens "
        "WHERE id_personnel = :id"));
    qUpdate.bindValue(QStringLiteral(":sens"), nouveauSens);
    qUpdate.bindValue(QStringLiteral(":id"), idPersonnel);

    if (!qUpdate.exec()) {
        s_erreurPointage = qUpdate.lastError().text();
        resultat.statut = PointageResultat::ErreurBase;
        resultat.messageErreur = s_erreurPointage;
        qDebug() << "Erreur mise a jour pointage :" << s_erreurPointage;
        return false;
    }

    resultat.statut = PointageResultat::Succes;
    resultat.idPersonnel = idPersonnel;
    resultat.codeBadge = badgeBase;
    resultat.nomComplet = prenom + QStringLiteral(" ") + nom;
    resultat.grade = grade;
    resultat.poste = poste;
    resultat.sens = nouveauSens;
    resultat.dateHeure = QDateTime::currentDateTime();
    return true;
}

// =====================================================================
//  HISTORIQUE DES POINTAGES
// =====================================================================
QSqlQueryModel *Pointage::afficherHistorique(bool aujourdhuiSeulement, const QSqlDatabase &db)
{
    const QSqlDatabase conn = resolveDb(db);
    PointageModel *model = new PointageModel();
    if (!conn.isValid() || !conn.isOpen())
        return model;

    QString sql = QStringLiteral(
        "SELECT p.id_personnel, "
        "       p.prenom || ' ' || p.nom AS agent, "
        "       p.code_badge, "
        "       p.dernier_sens AS sens, "
        "       TO_CHAR(p.dernier_pointage, 'DD/MM/YYYY HH24:MI:SS') AS date_heure "
        "FROM personnel p "
        "WHERE p.dernier_pointage IS NOT NULL ");

    if (aujourdhuiSeulement)
        sql += QStringLiteral("AND TRUNC(p.dernier_pointage) = TRUNC(SYSDATE) ");

    sql += QStringLiteral("ORDER BY p.dernier_pointage DESC");

    QSqlQuery query(conn);
    query.prepare(sql);
    if (!query.exec()) {
        s_erreurPointage = query.lastError().text();
        qDebug() << "Erreur afficherHistorique :" << s_erreurPointage;
    }

    model->setQuery(std::move(query));
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Agent"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Code badge"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Sens"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Date et heure"));
    return model;
}

QString Pointage::derniereErreur()
{
    return s_erreurPointage;
}

// =====================================================================
//  POINTAGEWIDGET : Interface complete du registre de presence Arduino
// =====================================================================
PointageWidget::PointageWidget(QWidget *parent)
    : QWidget(parent),
      m_serial(new QSerialPort(this)),
      m_comboPorts(nullptr),
      m_btnRefreshPorts(nullptr),
      m_btnConnecterArduino(nullptr),
      m_labelEtatArduino(nullptr),
      m_labelHardwareHint(nullptr),
      m_labelResultatScan(nullptr),
      m_labelDetailsScan(nullptr),
      m_inputTestId(nullptr),
      m_chkAujourdhui(nullptr),
      m_tablePointage(nullptr),
      m_modelPointage(nullptr)
{
    setObjectName(QStringLiteral("pagePointage"));
    construireInterface();

    connect(m_serial, &QSerialPort::readyRead, this, &PointageWidget::lireDonneesSerie);
    connect(m_serial, &QSerialPort::errorOccurred, this, &PointageWidget::gererErreurSerie);

    rafraichirPortsSerie();
    rafraichirHistoriquePointage();
}

PointageWidget::~PointageWidget()
{
    if (m_serial && m_serial->isOpen())
        m_serial->close();
    delete m_modelPointage;
}

void PointageWidget::construireInterface()
{
    QVBoxLayout *vPage = new QVBoxLayout(this);
    vPage->setSpacing(14);
    vPage->setContentsMargins(26, 22, 26, 18);

    QLabel *titre = new QLabel(QStringLiteral("Registre de présence (Pointage Arduino)"));
    titre->setProperty("class", QStringLiteral("pageTitle"));
    titre->setMinimumHeight(34);
    vPage->addWidget(titre);

    QLabel *sousTitre = new QLabel(QStringLiteral(
        "Saisie de l'ID badge sur clavier matriciel 4×4 (9600 bauds · protocole ID:<code>\\n · alternance ENTRÉE / SORTIE)"));
    sousTitre->setProperty("class", QStringLiteral("pageSubtitle"));
    vPage->addWidget(sousTitre);

    QFrame *separateur = new QFrame();
    separateur->setFrameShape(QFrame::HLine);
    separateur->setFrameShadow(QFrame::Plain);
    separateur->setProperty("class", QStringLiteral("separator"));
    vPage->addWidget(separateur);

    // ----- Carte 1 : liaison serie USB avec l'Arduino -----
    QFrame *carteSerial = new QFrame();
    carteSerial->setProperty("class", QStringLiteral("card"));
    carteSerial->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *laySerialOuter = new QVBoxLayout(carteSerial);
    laySerialOuter->setContentsMargins(18, 12, 18, 12);
    laySerialOuter->setSpacing(6);

    QHBoxLayout *laySerial = new QHBoxLayout();
    laySerial->setSpacing(12);

    m_comboPorts = new QComboBox();
    m_comboPorts->setMinimumWidth(250);
    m_btnRefreshPorts = new QPushButton(QStringLiteral("Actualiser ports"));
    m_btnRefreshPorts->setProperty("class", QStringLiteral("btnSecondary"));
    m_btnRefreshPorts->setCursor(Qt::PointingHandCursor);

    m_btnConnecterArduino = new QPushButton(QStringLiteral("Connecter Arduino (USB)"));
    m_btnConnecterArduino->setProperty("class", QStringLiteral("btnPrimary"));
    m_btnConnecterArduino->setCursor(Qt::PointingHandCursor);

    m_labelEtatArduino = new QLabel(QStringLiteral("Statut : Déconnecté"));
    m_labelEtatArduino->setStyleSheet(QStringLiteral("color: #C00000; font-weight: bold;"));

    laySerial->addWidget(new QLabel(QStringLiteral("Port série :")));
    laySerial->addWidget(m_comboPorts);
    laySerial->addWidget(m_btnRefreshPorts);
    laySerial->addWidget(m_btnConnecterArduino);
    laySerial->addSpacing(12);
    laySerial->addWidget(m_labelEtatArduino);
    laySerial->addStretch();
    laySerialOuter->addLayout(laySerial);

    m_labelHardwareHint = new QLabel();
    m_labelHardwareHint->setProperty("class", QStringLiteral("pageSubtitle"));
    m_labelHardwareHint->setWordWrap(true);
    laySerialOuter->addWidget(m_labelHardwareHint);

    vPage->addWidget(carteSerial);

    // ----- Carte 2 : dernier badge scanne + simulateur -----
    QFrame *carteResultat = new QFrame();
    carteResultat->setProperty("class", QStringLiteral("card"));
    carteResultat->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *layResultat = new QVBoxLayout(carteResultat);
    layResultat->setContentsMargins(20, 16, 20, 16);
    layResultat->setSpacing(6);

    QLabel *titreResultat = new QLabel(QStringLiteral("Dernier pointage"));
    titreResultat->setProperty("class", QStringLiteral("cardTitle"));
    layResultat->addWidget(titreResultat);

    m_labelResultatScan = new QLabel(QStringLiteral("En attente d'une saisie sur le clavier 4×4 (ID + #)..."));
    m_labelResultatScan->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: bold; color: #1F4E79;"));
    m_labelResultatScan->setWordWrap(true);
    layResultat->addWidget(m_labelResultatScan);

    m_labelDetailsScan = new QLabel(QStringLiteral("Aucune trame reçue pour le moment."));
    m_labelDetailsScan->setProperty("class", QStringLiteral("cardSubtitle"));
    m_labelDetailsScan->setWordWrap(true);
    layResultat->addWidget(m_labelDetailsScan);

    QHBoxLayout *layTest = new QHBoxLayout();
    layTest->setSpacing(8);
    m_inputTestId = new QLineEdit();
    m_inputTestId->setPlaceholderText(QStringLiteral("ID badge (ex: 001)"));
    m_inputTestId->setMaxLength(6);
    m_inputTestId->setMaximumWidth(180);
    QPushButton *btnSimuler = new QPushButton(QStringLiteral("Simuler un scan (sans Arduino)"));
    btnSimuler->setProperty("class", QStringLiteral("btnSecondary"));
    btnSimuler->setCursor(Qt::PointingHandCursor);
    layTest->addWidget(new QLabel(QStringLiteral("Simulation manuelle :")));
    layTest->addWidget(m_inputTestId);
    layTest->addWidget(btnSimuler);
    layTest->addStretch();
    layResultat->addSpacing(4);
    layResultat->addLayout(layTest);

    vPage->addWidget(carteResultat);

    // ----- Carte 3 : historique des pointages -----
    QFrame *carteHistorique = new QFrame();
    carteHistorique->setProperty("class", QStringLiteral("card"));
    carteHistorique->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *layHist = new QVBoxLayout(carteHistorique);
    layHist->setContentsMargins(18, 14, 18, 14);
    layHist->setSpacing(10);

    QHBoxLayout *layEnteteHist = new QHBoxLayout();
    QLabel *titreHist = new QLabel(QStringLiteral("Derniers pointages par agent"));
    titreHist->setProperty("class", QStringLiteral("cardTitle"));
    m_chkAujourdhui = new QCheckBox(QStringLiteral("Aujourd'hui uniquement"));
    QPushButton *btnRefreshHist = new QPushButton(QStringLiteral("Actualiser"));
    btnRefreshHist->setProperty("class", QStringLiteral("btnSecondary"));
    btnRefreshHist->setCursor(Qt::PointingHandCursor);

    layEnteteHist->addWidget(titreHist);
    layEnteteHist->addStretch();
    layEnteteHist->addWidget(m_chkAujourdhui);
    layEnteteHist->addWidget(btnRefreshHist);
    layHist->addLayout(layEnteteHist);

    m_tablePointage = new QTableView();
    m_tablePointage->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tablePointage->setAlternatingRowColors(true);
    m_tablePointage->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tablePointage->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tablePointage->setShowGrid(false);
    m_tablePointage->verticalHeader()->setVisible(false);
    m_tablePointage->verticalHeader()->setDefaultSectionSize(30);
    m_tablePointage->horizontalHeader()->setHighlightSections(false);
    m_tablePointage->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    layHist->addWidget(m_tablePointage, 1);

    vPage->addWidget(carteHistorique, 1);

    connect(m_btnRefreshPorts, &QPushButton::clicked, this, &PointageWidget::rafraichirPortsSerie);
    connect(m_btnConnecterArduino, &QPushButton::clicked, this, &PointageWidget::basculerConnexionArduino);
    connect(btnRefreshHist, &QPushButton::clicked, this, &PointageWidget::rafraichirHistoriquePointage);
    connect(m_chkAujourdhui, &QCheckBox::toggled, this, &PointageWidget::rafraichirHistoriquePointage);
    connect(btnSimuler, &QPushButton::clicked, this, &PointageWidget::simulerScanManuel);
    connect(m_inputTestId, &QLineEdit::returnPressed, this, &PointageWidget::simulerScanManuel);
}

void PointageWidget::refreshView()
{
    if (!m_serial->isOpen() && !m_sharedConnected)
        rafraichirPortsSerie();
    rafraichirHistoriquePointage();
}

void PointageWidget::setSharedSerialState(bool connected, const QString &port)
{
    m_sharedConnected = connected;
    m_sharedPort = port;

    if (m_serial && m_serial->isOpen())
        return; // Keep dedicated serial connection status if explicitly opened

    if (connected) {
        m_comboPorts->setEnabled(false);
        m_btnRefreshPorts->setEnabled(false);
        m_btnConnecterArduino->setEnabled(false);
        m_btnConnecterArduino->setText(QStringLiteral("Port partagé actif"));
        m_labelEtatArduino->setText(QStringLiteral("Statut : Connecté (partagé sur %1 · 9600 bauds)").arg(port));
        m_labelEtatArduino->setStyleSheet(QStringLiteral("color: #2E7D32; font-weight: bold;"));
        m_labelHardwareHint->setText(QStringLiteral(
            "Un seul Arduino Uno alimente Véhicules (RFID RC522) et Personnel (Clavier 4×4) en même temps sur %1. "
            "Tapez un code badge (1 à 6 chiffres) puis '#' sur le clavier.")
                                         .arg(port));
    } else {
        m_comboPorts->setEnabled(true);
        m_btnRefreshPorts->setEnabled(true);
        m_btnConnecterArduino->setText(QStringLiteral("Connecter Arduino (USB)"));
        mettreAJourEtatArduino(false);
        rafraichirPortsSerie();
    }
}

void PointageWidget::rafraichirPortsSerie()
{
    const QString selectionActuelle = m_comboPorts->currentData().toString();
    m_comboPorts->clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    if (ports.isEmpty()) {
        m_comboPorts->addItem(QStringLiteral("Aucun port série détecté"), QString());
        m_btnConnecterArduino->setEnabled(false);
        m_labelHardwareHint->setText(QStringLiteral(
            "Matériel Arduino non détecté : branchez la borne clavier 4×4 en USB (9600 bauds) "
            "puis cliquez sur « Actualiser ports », ou utilisez la simulation manuelle ci-dessous."));
        return;
    }

    int indexArduino = -1;
    for (int i = 0; i < ports.size(); ++i) {
        const QSerialPortInfo &info = ports[i];
        QString libelle = info.portName();
        if (!info.description().isEmpty())
            libelle += QStringLiteral(" — ") + info.description();
        m_comboPorts->addItem(libelle, info.portName());

        if (info.portName() == selectionActuelle)
            indexArduino = i;
        else if (indexArduino < 0 &&
                 (info.description().contains(QStringLiteral("Arduino"), Qt::CaseInsensitive) ||
                  info.manufacturer().contains(QStringLiteral("Arduino"), Qt::CaseInsensitive) ||
                  info.description().contains(QStringLiteral("CH340"), Qt::CaseInsensitive) ||
                  info.description().contains(QStringLiteral("USB-SERIAL"), Qt::CaseInsensitive))) {
            indexArduino = i;
        }
    }
    if (indexArduino >= 0)
        m_comboPorts->setCurrentIndex(indexArduino);

    m_btnConnecterArduino->setEnabled(true);
    m_labelHardwareHint->setText(QStringLiteral(
        "%1 port(s) série détecté(s). Sélectionnez l'Arduino puis cliquez sur « Connecter Arduino (USB) ».")
                                     .arg(ports.size()));
}

void PointageWidget::mettreAJourEtatArduino(bool connecte, const QString &portName, const QString &erreur)
{
    m_comboPorts->setEnabled(!connecte);
    m_btnRefreshPorts->setEnabled(!connecte);

    m_btnConnecterArduino->setText(connecte ? QStringLiteral("Déconnecter")
                                            : QStringLiteral("Connecter Arduino (USB)"));
    m_btnConnecterArduino->setProperty("class", connecte ? QStringLiteral("btnDanger")
                                                         : QStringLiteral("btnPrimary"));
    m_btnConnecterArduino->style()->unpolish(m_btnConnecterArduino);
    m_btnConnecterArduino->style()->polish(m_btnConnecterArduino);

    if (connecte) {
        m_labelEtatArduino->setText(QStringLiteral("Statut : Connecté sur %1 (9600 bauds)").arg(portName));
        m_labelEtatArduino->setStyleSheet(QStringLiteral("color: #2E7D32; font-weight: bold;"));
        m_labelHardwareHint->setText(QStringLiteral("Borne Arduino prête. Tapez un code badge (1 à 6 chiffres) puis '#'."));
    } else if (!erreur.isEmpty()) {
        m_labelEtatArduino->setText(QStringLiteral("Statut : Erreur (") + erreur + QStringLiteral(")"));
        m_labelEtatArduino->setStyleSheet(QStringLiteral("color: #C00000; font-weight: bold;"));
    } else {
        m_labelEtatArduino->setText(QStringLiteral("Statut : Déconnecté"));
        m_labelEtatArduino->setStyleSheet(QStringLiteral("color: #C00000; font-weight: bold;"));
    }
}

void PointageWidget::basculerConnexionArduino()
{
    if (m_serial->isOpen()) {
        m_serial->close();
        m_serialBuffer.clear();
        mettreAJourEtatArduino(false);
        emit statusMessage(QStringLiteral("Arduino pointage déconnecté."), 4000);
        return;
    }

    const QString portName = m_comboPorts->currentData().toString();
    if (portName.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Connexion Arduino (USB)"),
                                 QStringLiteral("Aucun port série valide sélectionné."));
        return;
    }

    m_serialBuffer.clear();
    m_serial->setPortName(portName);
    m_serial->setBaudRate(QSerialPort::Baud9600);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, QStringLiteral("Connexion Arduino (USB)"),
                              QStringLiteral("Impossible d'ouvrir le port %1 :\n%2")
                                  .arg(portName, m_serial->errorString()));
        return;
    }

    mettreAJourEtatArduino(true, portName);
    emit statusMessage(QStringLiteral("Arduino pointage connecté sur %1 (9600 bauds).").arg(portName), 5000);
}

void PointageWidget::lireDonneesSerie()
{
    m_serialBuffer.append(m_serial->readAll());
    const QStringList trames = Pointage::decouperTrames(m_serialBuffer);
    for (const QString &ligne : trames)
        traiterTrameSerie(ligne);
}

void PointageWidget::gererErreurSerie()
{
    if (!m_serial->isOpen())
        return;
    if (m_serial->error() == QSerialPort::NoError)
        return;

    const QString err = m_serial->errorString();
    m_serial->close();
    m_serialBuffer.clear();
    mettreAJourEtatArduino(false, QString(), err);
    emit statusMessage(QStringLiteral("Liaison série interrompue : ") + err, 6000);
}

void PointageWidget::simulerScanManuel()
{
    const QString saisie = m_inputTestId->text().trimmed();
    traiterTrameSerie(QStringLiteral("ID:") + saisie);
    m_inputTestId->clear();
}

void PointageWidget::traiterTrameSerie(const QString &ligne)
{
    if (!Pointage::estTrameId(ligne))
        return;

    QString codeBadge;
    if (!Pointage::extraireCodeBadge(ligne, codeBadge)) {
        PointageResultat invalide;
        invalide.statut = PointageResultat::TrameInvalide;
        invalide.messageErreur = QStringLiteral("Trame ignorée (ID invalide) : %1").arg(ligne);
        afficherResultatPointage(invalide);
        return;
    }

    QString detailsSchema;
    if (!Pointage::schemaPret(&detailsSchema)) {
        PointageResultat errSchema;
        errSchema.statut = PointageResultat::ErreurBase;
        errSchema.messageErreur = detailsSchema;
        afficherResultatPointage(errSchema);
        return;
    }

    PointageResultat resultat;
    Pointage::enregistrerPointage(codeBadge, resultat);
    afficherResultatPointage(resultat);

    if (resultat.statut == PointageResultat::Succes) {
        rafraichirHistoriquePointage();
        emit pointageRecorded();
    }
}

void PointageWidget::afficherResultatPointage(const PointageResultat &resultat)
{
    if (resultat.statut == PointageResultat::Succes) {
        const QString libSens = Pointage::libelleSens(resultat.sens);
        const QString heure = resultat.dateHeure.toString(QStringLiteral("HH:mm"));
        const QString texte = QStringLiteral("%1 — %2 — %3").arg(resultat.nomComplet, libSens, heure);

        m_labelResultatScan->setText(texte);
        if (resultat.sens == QStringLiteral("ENTREE"))
            m_labelResultatScan->setStyleSheet(QStringLiteral("font-size: 26px; font-weight: bold; color: #2E7D32;"));
        else
            m_labelResultatScan->setStyleSheet(QStringLiteral("font-size: 26px; font-weight: bold; color: #1F4E79;"));

        m_labelDetailsScan->setText(
            QStringLiteral("Badge : %1  |  Grade : %2  |  Poste : %3  |  Horodatage : %4")
                .arg(resultat.codeBadge,
                     resultat.grade.isEmpty() ? QStringLiteral("-") : resultat.grade,
                     resultat.poste.isEmpty() ? QStringLiteral("-") : resultat.poste,
                     resultat.dateHeure.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"))));

        emit statusMessage(QStringLiteral("Pointage enregistré : ") + texte, 6000);
        return;
    }

    if (resultat.statut == PointageResultat::IdInconnu) {
        m_labelResultatScan->setText(QStringLiteral("ID inconnu (%1)").arg(resultat.codeBadge));
        m_labelResultatScan->setStyleSheet(QStringLiteral("font-size: 26px; font-weight: bold; color: #C00000;"));
        m_labelDetailsScan->setText(QStringLiteral("Aucun agent ne correspond à ce code badge. Aucune modification en base."));
        emit statusMessage(QStringLiteral("ID inconnu (%1) — aucun pointage enregistré.").arg(resultat.codeBadge), 6000);
        return;
    }

    m_labelResultatScan->setText(QStringLiteral("Erreur de pointage"));
    m_labelResultatScan->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: bold; color: #C00000;"));
    m_labelDetailsScan->setText(resultat.messageErreur);
    emit statusMessage(QStringLiteral("Pointage : ") + resultat.messageErreur, 6000);
}

void PointageWidget::rafraichirHistoriquePointage()
{
    if (!m_tablePointage)
        return;

    QString detailsSchema;
    if (!Pointage::schemaPret(&detailsSchema)) {
        m_labelDetailsScan->setText(detailsSchema);
        return;
    }

    QSqlQueryModel *nouveau = Pointage::afficherHistorique(m_chkAujourdhui->isChecked());
    while (nouveau->canFetchMore())
        nouveau->fetchMore();

    m_tablePointage->setModel(nouveau);
    delete m_modelPointage;
    m_modelPointage = nouveau;

    if (m_modelPointage->columnCount() > 0) {
        QHeaderView *entete = m_tablePointage->horizontalHeader();
        entete->setSectionResizeMode(QHeaderView::Stretch);
        entete->setSectionResizeMode(0, QHeaderView::Fixed);
        entete->resizeSection(0, 70);
    }
}
