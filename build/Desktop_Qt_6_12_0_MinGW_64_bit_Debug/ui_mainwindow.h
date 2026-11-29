/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.12.0
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDateEdit>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTableView>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QWidget *centralwidget;
    QHBoxLayout *mainLayout;
    QWidget *sidebar;
    QVBoxLayout *sidebarLayout;
    QWidget *logoContainer;
    QVBoxLayout *logoLayout;
    QLabel *lblLogoImage;
    QLabel *lblLogo;
    QSpacerItem *sidebarSpacer1;
    QLabel *lblNav;
    QPushButton *btnDashboard;
    QPushButton *btnPersonnel;
    QPushButton *btnVehicules;
    QPushButton *btnMissions;
    QFrame *sidebarSep;
    QLabel *lblOutils;
    QPushButton *btnStatistiques;
    QPushButton *btnExportPDF;
    QSpacerItem *sidebarBottomSpacer;
    QLabel *lblVersion;
    QWidget *mainContent;
    QVBoxLayout *contentLayout;
    QWidget *headerBar;
    QHBoxLayout *headerLayout;
    QLabel *lblPageTitle;
    QSpacerItem *headerSpacer;
    QLabel *lblUser;
    QHBoxLayout *bodyLayout;
    QGroupBox *groupFormulaire;
    QVBoxLayout *formLayout;
    QHBoxLayout *rowId;
    QLabel *lblId;
    QLineEdit *lineId;
    QHBoxLayout *rowIntitule;
    QLabel *lblIntitule;
    QLineEdit *lineIntitule;
    QHBoxLayout *rowType;
    QLabel *lblType;
    QComboBox *comboType;
    QHBoxLayout *rowLieu;
    QLabel *lblLieu;
    QLineEdit *lineLieu;
    QHBoxLayout *rowDate;
    QLabel *lblDate;
    QDateEdit *dateEdit;
    QHBoxLayout *rowPriorite;
    QLabel *lblPriorite;
    QComboBox *comboPriorite;
    QHBoxLayout *rowEtat;
    QLabel *lblEtat;
    QComboBox *comboEtat;
    QLabel *lblDescription;
    QTextEdit *textDescription;
    QHBoxLayout *crudButtonsLayout;
    QPushButton *btnAjouter;
    QPushButton *btnModifier;
    QPushButton *btnSupprimer;
    QFrame *separateurMetier;
    QLabel *lblMetiersTitle;
    QHBoxLayout *metierLayout;
    QPushButton *btnPriorisation;
    QPushButton *btnAffectation;
    QSpacerItem *formSpacer;
    QWidget *tableArea;
    QVBoxLayout *tableLayout;
    QHBoxLayout *searchBarLayout;
    QLineEdit *lineRecherche;
    QSpacerItem *searchSpacer;
    QLabel *lblTri;
    QComboBox *comboTri;
    QTableView *tableMissions;
    QHBoxLayout *statusBarLayout;
    QLabel *lblNbMissions;
    QSpacerItem *statusSpacer;
    QLabel *lblAlerte;
    QWidget *statsPanel;
    QVBoxLayout *statsPanelLayout;
    QLabel *lblStatsTitre;
    QFrame *sepStats;
    QWidget *chartPlaceholder;
    QVBoxLayout *chartHolderLayout;
    QFrame *sepStats2;
    QLabel *lblLegende;
    QSpacerItem *statsBottomSpacer;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName("MainWindow");
        MainWindow->resize(1400, 780);
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName("centralwidget");
        mainLayout = new QHBoxLayout(centralwidget);
        mainLayout->setSpacing(0);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(0, 0, 0, 0);
        sidebar = new QWidget(centralwidget);
        sidebar->setObjectName("sidebar");
        sidebar->setMinimumSize(QSize(220, 0));
        sidebar->setMaximumSize(QSize(220, 16777215));
        sidebar->setStyleSheet(QString::fromUtf8("QWidget#sidebar { background-color: #1F4E79; }"));
        sidebarLayout = new QVBoxLayout(sidebar);
        sidebarLayout->setSpacing(2);
        sidebarLayout->setObjectName("sidebarLayout");
        sidebarLayout->setContentsMargins(0, 0, 0, 0);
        logoContainer = new QWidget(sidebar);
        logoContainer->setObjectName("logoContainer");
        logoContainer->setMinimumSize(QSize(0, 160));
        logoContainer->setStyleSheet(QString::fromUtf8("QWidget#logoContainer { background-color: #163A5C; border-bottom: 2px solid #DC3C2D; }"));
        logoLayout = new QVBoxLayout(logoContainer);
        logoLayout->setSpacing(5);
        logoLayout->setObjectName("logoLayout");
        logoLayout->setContentsMargins(10, 15, 10, 10);
        lblLogoImage = new QLabel(logoContainer);
        lblLogoImage->setObjectName("lblLogoImage");
        lblLogoImage->setMinimumSize(QSize(80, 80));
        lblLogoImage->setMaximumSize(QSize(80, 80));
        lblLogoImage->setStyleSheet(QString::fromUtf8("QLabel { border: none; background: transparent; }"));
        lblLogoImage->setPixmap(QPixmap(QString::fromUtf8(":/ressources/logo.png")));
        lblLogoImage->setScaledContents(true);
        lblLogoImage->setAlignment(Qt::AlignCenter);

        logoLayout->addWidget(lblLogoImage, 0, Qt::AlignHCenter);

        lblLogo = new QLabel(logoContainer);
        lblLogo->setObjectName("lblLogo");
        lblLogo->setStyleSheet(QString::fromUtf8("QLabel { color: #FFFFFF; font-size: 13px; font-weight: bold; font-family: Arial; border: none; background: transparent; }"));
        lblLogo->setAlignment(Qt::AlignCenter);
        lblLogo->setWordWrap(true);

        logoLayout->addWidget(lblLogo, 0, Qt::AlignHCenter);


        sidebarLayout->addWidget(logoContainer);

        sidebarSpacer1 = new QSpacerItem(20, 15, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Fixed);

        sidebarLayout->addItem(sidebarSpacer1);

        lblNav = new QLabel(sidebar);
        lblNav->setObjectName("lblNav");
        lblNav->setStyleSheet(QString::fromUtf8("QLabel { color: #8AACCC; font-size: 11px; font-weight: bold; font-family: Arial; padding: 5px 20px; }"));

        sidebarLayout->addWidget(lblNav);

        btnDashboard = new QPushButton(sidebar);
        btnDashboard->setObjectName("btnDashboard");
        btnDashboard->setMinimumSize(QSize(0, 45));
        btnDashboard->setStyleSheet(QString::fromUtf8("QPushButton { background-color: transparent; color: #C0D8EC; font-size: 14px; font-family: Arial; text-align: left; padding: 10px 20px; border: none; border-left: 3px solid transparent; } QPushButton:hover { background-color: #2A6090; color: #FFFFFF; border-left: 3px solid #DC3C2D; }"));

        sidebarLayout->addWidget(btnDashboard);

        btnPersonnel = new QPushButton(sidebar);
        btnPersonnel->setObjectName("btnPersonnel");
        btnPersonnel->setMinimumSize(QSize(0, 45));
        btnPersonnel->setStyleSheet(QString::fromUtf8("QPushButton { background-color: transparent; color: #C0D8EC; font-size: 14px; font-family: Arial; text-align: left; padding: 10px 20px; border: none; border-left: 3px solid transparent; } QPushButton:hover { background-color: #2A6090; color: #FFFFFF; border-left: 3px solid #DC3C2D; }"));

        sidebarLayout->addWidget(btnPersonnel);

        btnVehicules = new QPushButton(sidebar);
        btnVehicules->setObjectName("btnVehicules");
        btnVehicules->setMinimumSize(QSize(0, 45));
        btnVehicules->setStyleSheet(QString::fromUtf8("QPushButton { background-color: transparent; color: #C0D8EC; font-size: 14px; font-family: Arial; text-align: left; padding: 10px 20px; border: none; border-left: 3px solid transparent; } QPushButton:hover { background-color: #2A6090; color: #FFFFFF; border-left: 3px solid #DC3C2D; }"));

        sidebarLayout->addWidget(btnVehicules);

        btnMissions = new QPushButton(sidebar);
        btnMissions->setObjectName("btnMissions");
        btnMissions->setMinimumSize(QSize(0, 45));
        btnMissions->setStyleSheet(QString::fromUtf8("QPushButton { background-color: #2A6090; color: #FFFFFF; font-size: 14px; font-family: Arial; font-weight: bold; text-align: left; padding: 10px 20px; border: none; border-left: 3px solid #DC3C2D; } QPushButton:hover { background-color: #2A6090; color: #FFFFFF; }"));

        sidebarLayout->addWidget(btnMissions);

        sidebarSep = new QFrame(sidebar);
        sidebarSep->setObjectName("sidebarSep");
        sidebarSep->setStyleSheet(QString::fromUtf8("QFrame { background-color: #2A6090; max-height: 1px; margin: 10px 15px; }"));
        sidebarSep->setFrameShape(QFrame::HLine);

        sidebarLayout->addWidget(sidebarSep);

        lblOutils = new QLabel(sidebar);
        lblOutils->setObjectName("lblOutils");
        lblOutils->setStyleSheet(QString::fromUtf8("QLabel { color: #8AACCC; font-size: 11px; font-weight: bold; font-family: Arial; padding: 5px 20px; }"));

        sidebarLayout->addWidget(lblOutils);

        btnStatistiques = new QPushButton(sidebar);
        btnStatistiques->setObjectName("btnStatistiques");
        btnStatistiques->setMinimumSize(QSize(0, 45));
        btnStatistiques->setStyleSheet(QString::fromUtf8("QPushButton { background-color: transparent; color: #C0D8EC; font-size: 14px; font-family: Arial; text-align: left; padding: 10px 20px; border: none; border-left: 3px solid transparent; } QPushButton:hover { background-color: #2A6090; color: #FFFFFF; border-left: 3px solid #DC3C2D; }"));

        sidebarLayout->addWidget(btnStatistiques);

        btnExportPDF = new QPushButton(sidebar);
        btnExportPDF->setObjectName("btnExportPDF");
        btnExportPDF->setMinimumSize(QSize(0, 45));
        btnExportPDF->setStyleSheet(QString::fromUtf8("QPushButton { background-color: transparent; color: #C0D8EC; font-size: 14px; font-family: Arial; text-align: left; padding: 10px 20px; border: none; border-left: 3px solid transparent; } QPushButton:hover { background-color: #2A6090; color: #FFFFFF; border-left: 3px solid #DC3C2D; }"));

        sidebarLayout->addWidget(btnExportPDF);

        sidebarBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        sidebarLayout->addItem(sidebarBottomSpacer);

        lblVersion = new QLabel(sidebar);
        lblVersion->setObjectName("lblVersion");
        lblVersion->setStyleSheet(QString::fromUtf8("QLabel { color: #5A8AAF; font-size: 10px; font-family: Arial; padding: 10px; }"));
        lblVersion->setAlignment(Qt::AlignCenter);

        sidebarLayout->addWidget(lblVersion);


        mainLayout->addWidget(sidebar);

        mainContent = new QWidget(centralwidget);
        mainContent->setObjectName("mainContent");
        mainContent->setStyleSheet(QString::fromUtf8("QWidget#mainContent { background-color: #F2F2F2; }"));
        contentLayout = new QVBoxLayout(mainContent);
        contentLayout->setSpacing(12);
        contentLayout->setObjectName("contentLayout");
        contentLayout->setContentsMargins(20, 15, 20, 15);
        headerBar = new QWidget(mainContent);
        headerBar->setObjectName("headerBar");
        headerBar->setMinimumSize(QSize(0, 50));
        headerBar->setMaximumSize(QSize(16777215, 50));
        headerBar->setStyleSheet(QString::fromUtf8("QWidget#headerBar { background-color: #FFFFFF; border-radius: 8px; border: 1px solid #E0E0E0; }"));
        headerLayout = new QHBoxLayout(headerBar);
        headerLayout->setObjectName("headerLayout");
        headerLayout->setContentsMargins(15, -1, 15, -1);
        lblPageTitle = new QLabel(headerBar);
        lblPageTitle->setObjectName("lblPageTitle");
        lblPageTitle->setStyleSheet(QString::fromUtf8("QLabel { color: #1F4E79; font-size: 18px; font-weight: bold; font-family: Arial; border: none; }"));

        headerLayout->addWidget(lblPageTitle);

        headerSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        headerLayout->addItem(headerSpacer);

        lblUser = new QLabel(headerBar);
        lblUser->setObjectName("lblUser");
        lblUser->setStyleSheet(QString::fromUtf8("QLabel { color: #666666; font-size: 12px; font-family: Arial; border: none; }"));

        headerLayout->addWidget(lblUser);


        contentLayout->addWidget(headerBar);

        bodyLayout = new QHBoxLayout();
        bodyLayout->setSpacing(12);
        bodyLayout->setObjectName("bodyLayout");
        groupFormulaire = new QGroupBox(mainContent);
        groupFormulaire->setObjectName("groupFormulaire");
        groupFormulaire->setMinimumSize(QSize(320, 0));
        groupFormulaire->setMaximumSize(QSize(370, 16777215));
        groupFormulaire->setStyleSheet(QString::fromUtf8("QGroupBox { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 8px; font-size: 14px; font-weight: bold; font-family: Arial; color: #1F4E79; padding-top: 20px; margin-top: 10px; } QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 8px; }"));
        formLayout = new QVBoxLayout(groupFormulaire);
        formLayout->setSpacing(6);
        formLayout->setObjectName("formLayout");
        formLayout->setContentsMargins(15, 25, 15, 10);
        rowId = new QHBoxLayout();
        rowId->setObjectName("rowId");
        lblId = new QLabel(groupFormulaire);
        lblId->setObjectName("lblId");
        lblId->setMinimumSize(QSize(90, 0));
        lblId->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        rowId->addWidget(lblId);

        lineId = new QLineEdit(groupFormulaire);
        lineId->setObjectName("lineId");
        lineId->setReadOnly(false);
        lineId->setStyleSheet(QString::fromUtf8("QLineEdit { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; } QLineEdit:focus { border: 2px solid #1F4E79; background-color: #FFFFFF; }"));

        rowId->addWidget(lineId);


        formLayout->addLayout(rowId);

        rowIntitule = new QHBoxLayout();
        rowIntitule->setObjectName("rowIntitule");
        lblIntitule = new QLabel(groupFormulaire);
        lblIntitule->setObjectName("lblIntitule");
        lblIntitule->setMinimumSize(QSize(90, 0));
        lblIntitule->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        rowIntitule->addWidget(lblIntitule);

        lineIntitule = new QLineEdit(groupFormulaire);
        lineIntitule->setObjectName("lineIntitule");
        lineIntitule->setStyleSheet(QString::fromUtf8("QLineEdit { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; } QLineEdit:focus { border: 2px solid #1F4E79; background-color: #FFFFFF; }"));

        rowIntitule->addWidget(lineIntitule);


        formLayout->addLayout(rowIntitule);

        rowType = new QHBoxLayout();
        rowType->setObjectName("rowType");
        lblType = new QLabel(groupFormulaire);
        lblType->setObjectName("lblType");
        lblType->setMinimumSize(QSize(90, 0));
        lblType->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        rowType->addWidget(lblType);

        comboType = new QComboBox(groupFormulaire);
        comboType->addItem(QString());
        comboType->addItem(QString());
        comboType->addItem(QString());
        comboType->addItem(QString());
        comboType->addItem(QString());
        comboType->addItem(QString());
        comboType->addItem(QString());
        comboType->setObjectName("comboType");
        comboType->setStyleSheet(QString::fromUtf8("QComboBox { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; }"));

        rowType->addWidget(comboType);


        formLayout->addLayout(rowType);

        rowLieu = new QHBoxLayout();
        rowLieu->setObjectName("rowLieu");
        lblLieu = new QLabel(groupFormulaire);
        lblLieu->setObjectName("lblLieu");
        lblLieu->setMinimumSize(QSize(90, 0));
        lblLieu->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        rowLieu->addWidget(lblLieu);

        lineLieu = new QLineEdit(groupFormulaire);
        lineLieu->setObjectName("lineLieu");
        lineLieu->setStyleSheet(QString::fromUtf8("QLineEdit { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; } QLineEdit:focus { border: 2px solid #1F4E79; background-color: #FFFFFF; }"));

        rowLieu->addWidget(lineLieu);


        formLayout->addLayout(rowLieu);

        rowDate = new QHBoxLayout();
        rowDate->setObjectName("rowDate");
        lblDate = new QLabel(groupFormulaire);
        lblDate->setObjectName("lblDate");
        lblDate->setMinimumSize(QSize(90, 0));
        lblDate->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        rowDate->addWidget(lblDate);

        dateEdit = new QDateEdit(groupFormulaire);
        dateEdit->setObjectName("dateEdit");
        dateEdit->setCalendarPopup(true);
        dateEdit->setStyleSheet(QString::fromUtf8("QDateEdit { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; }"));

        rowDate->addWidget(dateEdit);


        formLayout->addLayout(rowDate);

        rowPriorite = new QHBoxLayout();
        rowPriorite->setObjectName("rowPriorite");
        lblPriorite = new QLabel(groupFormulaire);
        lblPriorite->setObjectName("lblPriorite");
        lblPriorite->setMinimumSize(QSize(90, 0));
        lblPriorite->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        rowPriorite->addWidget(lblPriorite);

        comboPriorite = new QComboBox(groupFormulaire);
        comboPriorite->addItem(QString());
        comboPriorite->addItem(QString());
        comboPriorite->addItem(QString());
        comboPriorite->setObjectName("comboPriorite");
        comboPriorite->setStyleSheet(QString::fromUtf8("QComboBox { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; }"));

        rowPriorite->addWidget(comboPriorite);


        formLayout->addLayout(rowPriorite);

        rowEtat = new QHBoxLayout();
        rowEtat->setObjectName("rowEtat");
        lblEtat = new QLabel(groupFormulaire);
        lblEtat->setObjectName("lblEtat");
        lblEtat->setMinimumSize(QSize(90, 0));
        lblEtat->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        rowEtat->addWidget(lblEtat);

        comboEtat = new QComboBox(groupFormulaire);
        comboEtat->addItem(QString());
        comboEtat->addItem(QString());
        comboEtat->addItem(QString());
        comboEtat->addItem(QString());
        comboEtat->setObjectName("comboEtat");
        comboEtat->setStyleSheet(QString::fromUtf8("QComboBox { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; }"));

        rowEtat->addWidget(comboEtat);


        formLayout->addLayout(rowEtat);

        lblDescription = new QLabel(groupFormulaire);
        lblDescription->setObjectName("lblDescription");
        lblDescription->setStyleSheet(QString::fromUtf8("QLabel { color: #333333; font-weight: normal; font-size: 12px; border: none; }"));

        formLayout->addWidget(lblDescription);

        textDescription = new QTextEdit(groupFormulaire);
        textDescription->setObjectName("textDescription");
        textDescription->setMaximumSize(QSize(16777215, 60));
        textDescription->setStyleSheet(QString::fromUtf8("QTextEdit { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; } QTextEdit:focus { border: 2px solid #1F4E79; background-color: #FFFFFF; }"));

        formLayout->addWidget(textDescription);

        crudButtonsLayout = new QHBoxLayout();
        crudButtonsLayout->setSpacing(8);
        crudButtonsLayout->setObjectName("crudButtonsLayout");
        btnAjouter = new QPushButton(groupFormulaire);
        btnAjouter->setObjectName("btnAjouter");
        btnAjouter->setMinimumSize(QSize(0, 36));
        btnAjouter->setStyleSheet(QString::fromUtf8("QPushButton { background-color: #1F4E79; color: #FFFFFF; border: none; border-radius: 4px; font-size: 12px; font-weight: bold; font-family: Arial; padding: 8px 16px; } QPushButton:hover { background-color: #2A6090; } QPushButton:pressed { background-color: #163A5C; }"));

        crudButtonsLayout->addWidget(btnAjouter);

        btnModifier = new QPushButton(groupFormulaire);
        btnModifier->setObjectName("btnModifier");
        btnModifier->setMinimumSize(QSize(0, 36));
        btnModifier->setStyleSheet(QString::fromUtf8("QPushButton { background-color: #E8A317; color: #FFFFFF; border: none; border-radius: 4px; font-size: 12px; font-weight: bold; font-family: Arial; padding: 8px 16px; } QPushButton:hover { background-color: #D4950F; } QPushButton:pressed { background-color: #B8800A; }"));

        crudButtonsLayout->addWidget(btnModifier);

        btnSupprimer = new QPushButton(groupFormulaire);
        btnSupprimer->setObjectName("btnSupprimer");
        btnSupprimer->setMinimumSize(QSize(0, 36));
        btnSupprimer->setStyleSheet(QString::fromUtf8("QPushButton { background-color: #DC3C2D; color: #FFFFFF; border: none; border-radius: 4px; font-size: 12px; font-weight: bold; font-family: Arial; padding: 8px 16px; } QPushButton:hover { background-color: #C43020; } QPushButton:pressed { background-color: #A02818; }"));

        crudButtonsLayout->addWidget(btnSupprimer);


        formLayout->addLayout(crudButtonsLayout);

        separateurMetier = new QFrame(groupFormulaire);
        separateurMetier->setObjectName("separateurMetier");
        separateurMetier->setStyleSheet(QString::fromUtf8("QFrame { background-color: #E0E0E0; max-height: 1px; margin: 5px 0; }"));
        separateurMetier->setFrameShape(QFrame::HLine);

        formLayout->addWidget(separateurMetier);

        lblMetiersTitle = new QLabel(groupFormulaire);
        lblMetiersTitle->setObjectName("lblMetiersTitle");
        lblMetiersTitle->setStyleSheet(QString::fromUtf8("QLabel { color: #1F4E79; font-size: 12px; font-weight: bold; border: none; }"));

        formLayout->addWidget(lblMetiersTitle);

        metierLayout = new QHBoxLayout();
        metierLayout->setObjectName("metierLayout");
        btnPriorisation = new QPushButton(groupFormulaire);
        btnPriorisation->setObjectName("btnPriorisation");
        btnPriorisation->setMinimumSize(QSize(0, 34));
        btnPriorisation->setStyleSheet(QString::fromUtf8("QPushButton { background-color: #FFFFFF; color: #1F4E79; border: 2px solid #1F4E79; border-radius: 4px; font-size: 11px; font-weight: bold; font-family: Arial; padding: 6px 12px; } QPushButton:hover { background-color: #1F4E79; color: #FFFFFF; }"));

        metierLayout->addWidget(btnPriorisation);

        btnAffectation = new QPushButton(groupFormulaire);
        btnAffectation->setObjectName("btnAffectation");
        btnAffectation->setMinimumSize(QSize(0, 34));
        btnAffectation->setStyleSheet(QString::fromUtf8("QPushButton { background-color: #FFFFFF; color: #1F4E79; border: 2px solid #1F4E79; border-radius: 4px; font-size: 11px; font-weight: bold; font-family: Arial; padding: 6px 12px; } QPushButton:hover { background-color: #1F4E79; color: #FFFFFF; }"));

        metierLayout->addWidget(btnAffectation);


        formLayout->addLayout(metierLayout);

        formSpacer = new QSpacerItem(20, 10, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        formLayout->addItem(formSpacer);


        bodyLayout->addWidget(groupFormulaire);

        tableArea = new QWidget(mainContent);
        tableArea->setObjectName("tableArea");
        tableArea->setStyleSheet(QString::fromUtf8("QWidget#tableArea { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 8px; }"));
        tableLayout = new QVBoxLayout(tableArea);
        tableLayout->setSpacing(10);
        tableLayout->setObjectName("tableLayout");
        tableLayout->setContentsMargins(15, 15, 15, 15);
        searchBarLayout = new QHBoxLayout();
        searchBarLayout->setSpacing(10);
        searchBarLayout->setObjectName("searchBarLayout");
        lineRecherche = new QLineEdit(tableArea);
        lineRecherche->setObjectName("lineRecherche");
        lineRecherche->setMinimumSize(QSize(250, 34));
        lineRecherche->setStyleSheet(QString::fromUtf8("QLineEdit { border: 1px solid #D0D0D0; border-radius: 17px; padding: 6px 15px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; } QLineEdit:focus { border: 2px solid #1F4E79; background-color: #FFFFFF; }"));

        searchBarLayout->addWidget(lineRecherche);

        searchSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        searchBarLayout->addItem(searchSpacer);

        lblTri = new QLabel(tableArea);
        lblTri->setObjectName("lblTri");
        lblTri->setStyleSheet(QString::fromUtf8("QLabel { color: #666666; font-size: 12px; font-family: Arial; border: none; }"));

        searchBarLayout->addWidget(lblTri);

        comboTri = new QComboBox(tableArea);
        comboTri->addItem(QString());
        comboTri->addItem(QString());
        comboTri->addItem(QString());
        comboTri->addItem(QString());
        comboTri->addItem(QString());
        comboTri->addItem(QString());
        comboTri->setObjectName("comboTri");
        comboTri->setMinimumSize(QSize(150, 34));
        comboTri->setStyleSheet(QString::fromUtf8("QComboBox { border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; background-color: #F9F9F9; font-size: 12px; font-family: Arial; }"));

        searchBarLayout->addWidget(comboTri);


        tableLayout->addLayout(searchBarLayout);

        tableMissions = new QTableView(tableArea);
        tableMissions->setObjectName("tableMissions");
        tableMissions->setStyleSheet(QString::fromUtf8("QTableView { border: 1px solid #E0E0E0; border-radius: 4px; gridline-color: #F0F0F0; selection-background-color: #1F4E79; selection-color: #FFFFFF; font-size: 12px; font-family: Arial; alternate-background-color: #F9FBFD; } QHeaderView::section { background-color: #1F4E79; color: #FFFFFF; padding: 8px; border: none; font-size: 12px; font-weight: bold; font-family: Arial; } QTableView::item { padding: 6px; } QTableView::item:hover { background-color: #E8F0F8; }"));
        tableMissions->setAlternatingRowColors(true);
        tableMissions->setSelectionBehavior(QAbstractItemView::SelectRows);
        tableMissions->setSelectionMode(QAbstractItemView::SingleSelection);

        tableLayout->addWidget(tableMissions);

        statusBarLayout = new QHBoxLayout();
        statusBarLayout->setObjectName("statusBarLayout");
        lblNbMissions = new QLabel(tableArea);
        lblNbMissions->setObjectName("lblNbMissions");
        lblNbMissions->setStyleSheet(QString::fromUtf8("QLabel { color: #888888; font-size: 11px; font-family: Arial; border: none; }"));

        statusBarLayout->addWidget(lblNbMissions);

        statusSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        statusBarLayout->addItem(statusSpacer);

        lblAlerte = new QLabel(tableArea);
        lblAlerte->setObjectName("lblAlerte");
        lblAlerte->setStyleSheet(QString::fromUtf8("QLabel { color: #DC3C2D; font-size: 11px; font-weight: bold; font-family: Arial; border: none; }"));

        statusBarLayout->addWidget(lblAlerte);


        tableLayout->addLayout(statusBarLayout);


        bodyLayout->addWidget(tableArea);

        statsPanel = new QWidget(mainContent);
        statsPanel->setObjectName("statsPanel");
        statsPanel->setMinimumSize(QSize(250, 0));
        statsPanel->setMaximumSize(QSize(270, 16777215));
        statsPanel->setStyleSheet(QString::fromUtf8("QWidget#statsPanel { background-color: #FFFFFF; border: 1px solid #E0E0E0; border-radius: 8px; }"));
        statsPanelLayout = new QVBoxLayout(statsPanel);
        statsPanelLayout->setSpacing(8);
        statsPanelLayout->setObjectName("statsPanelLayout");
        statsPanelLayout->setContentsMargins(12, 12, 12, 12);
        lblStatsTitre = new QLabel(statsPanel);
        lblStatsTitre->setObjectName("lblStatsTitre");
        lblStatsTitre->setStyleSheet(QString::fromUtf8("QLabel { color: #1F4E79; font-size: 13px; font-weight: bold; font-family: Arial; border: none; }"));

        statsPanelLayout->addWidget(lblStatsTitre);

        sepStats = new QFrame(statsPanel);
        sepStats->setObjectName("sepStats");
        sepStats->setStyleSheet(QString::fromUtf8("QFrame { background-color: #E0E0E0; max-height: 1px; }"));
        sepStats->setFrameShape(QFrame::HLine);

        statsPanelLayout->addWidget(sepStats);

        chartPlaceholder = new QWidget(statsPanel);
        chartPlaceholder->setObjectName("chartPlaceholder");
        chartPlaceholder->setMinimumSize(QSize(0, 200));
        chartPlaceholder->setStyleSheet(QString::fromUtf8("QWidget { border: none; background: transparent; }"));
        chartHolderLayout = new QVBoxLayout(chartPlaceholder);
        chartHolderLayout->setSpacing(0);
        chartHolderLayout->setObjectName("chartHolderLayout");
        chartHolderLayout->setContentsMargins(0, 0, 0, 0);

        statsPanelLayout->addWidget(chartPlaceholder);

        sepStats2 = new QFrame(statsPanel);
        sepStats2->setObjectName("sepStats2");
        sepStats2->setStyleSheet(QString::fromUtf8("QFrame { background-color: #E0E0E0; max-height: 1px; }"));
        sepStats2->setFrameShape(QFrame::HLine);

        statsPanelLayout->addWidget(sepStats2);

        lblLegende = new QLabel(statsPanel);
        lblLegende->setObjectName("lblLegende");
        lblLegende->setStyleSheet(QString::fromUtf8("QLabel { color: #444444; font-size: 11px; font-family: Arial; border: none; }"));
        lblLegende->setWordWrap(true);
        lblLegende->setAlignment(Qt::AlignTop|Qt::AlignLeft);

        statsPanelLayout->addWidget(lblLegende);

        statsBottomSpacer = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        statsPanelLayout->addItem(statsBottomSpacer);


        bodyLayout->addWidget(statsPanel);


        contentLayout->addLayout(bodyLayout);


        mainLayout->addWidget(mainContent);

        MainWindow->setCentralWidget(centralwidget);

        retranslateUi(MainWindow);

        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "Smart Fire Station Management", nullptr));
        lblLogoImage->setText(QString());
        lblLogo->setText(QCoreApplication::translate("MainWindow", "Smart Fire\n"
"Station Management", nullptr));
        lblNav->setText(QCoreApplication::translate("MainWindow", "  NAVIGATION", nullptr));
        btnDashboard->setText(QCoreApplication::translate("MainWindow", "  Dashboard", nullptr));
        btnPersonnel->setText(QCoreApplication::translate("MainWindow", "  Personnel", nullptr));
        btnVehicules->setText(QCoreApplication::translate("MainWindow", "  Vehicules", nullptr));
        btnMissions->setText(QCoreApplication::translate("MainWindow", "  Missions", nullptr));
        lblOutils->setText(QCoreApplication::translate("MainWindow", "  OUTILS", nullptr));
        btnStatistiques->setText(QCoreApplication::translate("MainWindow", "  Statistiques", nullptr));
        btnExportPDF->setText(QCoreApplication::translate("MainWindow", "  Export PDF", nullptr));
        lblVersion->setText(QCoreApplication::translate("MainWindow", "v1.0 - Team 2A - 2025/2026", nullptr));
        lblPageTitle->setText(QCoreApplication::translate("MainWindow", "Gestion des Missions", nullptr));
        lblUser->setText(QCoreApplication::translate("MainWindow", "Responsable operationnel", nullptr));
        groupFormulaire->setTitle(QCoreApplication::translate("MainWindow", "Formulaire Mission", nullptr));
        lblId->setText(QCoreApplication::translate("MainWindow", "ID :", nullptr));
        lineId->setPlaceholderText(QCoreApplication::translate("MainWindow", "Entrez l'ID", nullptr));
        lblIntitule->setText(QCoreApplication::translate("MainWindow", "Intitule :", nullptr));
        lineIntitule->setPlaceholderText(QCoreApplication::translate("MainWindow", "Titre de la mission", nullptr));
        lblType->setText(QCoreApplication::translate("MainWindow", "Type :", nullptr));
        comboType->setItemText(0, QCoreApplication::translate("MainWindow", "Incendie", nullptr));
        comboType->setItemText(1, QCoreApplication::translate("MainWindow", "Secours a personne", nullptr));
        comboType->setItemText(2, QCoreApplication::translate("MainWindow", "Accident de la route", nullptr));
        comboType->setItemText(3, QCoreApplication::translate("MainWindow", "Inondation", nullptr));
        comboType->setItemText(4, QCoreApplication::translate("MainWindow", "Risque chimique", nullptr));
        comboType->setItemText(5, QCoreApplication::translate("MainWindow", "Assistance technique", nullptr));
        comboType->setItemText(6, QCoreApplication::translate("MainWindow", "Autre", nullptr));

        lblLieu->setText(QCoreApplication::translate("MainWindow", "Lieu :", nullptr));
        lineLieu->setPlaceholderText(QCoreApplication::translate("MainWindow", "Adresse ou zone", nullptr));
        lblDate->setText(QCoreApplication::translate("MainWindow", "Date :", nullptr));
        dateEdit->setDisplayFormat(QCoreApplication::translate("MainWindow", "dd/MM/yyyy", nullptr));
        lblPriorite->setText(QCoreApplication::translate("MainWindow", "Priorite :", nullptr));
        comboPriorite->setItemText(0, QCoreApplication::translate("MainWindow", "Haute", nullptr));
        comboPriorite->setItemText(1, QCoreApplication::translate("MainWindow", "Moyenne", nullptr));
        comboPriorite->setItemText(2, QCoreApplication::translate("MainWindow", "Basse", nullptr));

        lblEtat->setText(QCoreApplication::translate("MainWindow", "Etat :", nullptr));
        comboEtat->setItemText(0, QCoreApplication::translate("MainWindow", "Planifiee", nullptr));
        comboEtat->setItemText(1, QCoreApplication::translate("MainWindow", "En cours", nullptr));
        comboEtat->setItemText(2, QCoreApplication::translate("MainWindow", "Terminee", nullptr));
        comboEtat->setItemText(3, QCoreApplication::translate("MainWindow", "Annulee", nullptr));

        lblDescription->setText(QCoreApplication::translate("MainWindow", "Description :", nullptr));
        btnAjouter->setText(QCoreApplication::translate("MainWindow", "Ajouter", nullptr));
        btnModifier->setText(QCoreApplication::translate("MainWindow", "Modifier", nullptr));
        btnSupprimer->setText(QCoreApplication::translate("MainWindow", "Supprimer", nullptr));
        lblMetiersTitle->setText(QCoreApplication::translate("MainWindow", "Fonctionnalites Metier", nullptr));
        btnPriorisation->setText(QCoreApplication::translate("MainWindow", "Priorisation auto", nullptr));
        btnAffectation->setText(QCoreApplication::translate("MainWindow", "Affectation", nullptr));
        lineRecherche->setPlaceholderText(QCoreApplication::translate("MainWindow", "Rechercher par ID, type ou lieu...", nullptr));
        lblTri->setText(QCoreApplication::translate("MainWindow", "Trier par :", nullptr));
        comboTri->setItemText(0, QCoreApplication::translate("MainWindow", "ID (croissant)", nullptr));
        comboTri->setItemText(1, QCoreApplication::translate("MainWindow", "Priorite (haute-basse)", nullptr));
        comboTri->setItemText(2, QCoreApplication::translate("MainWindow", "Priorite (basse-haute)", nullptr));
        comboTri->setItemText(3, QCoreApplication::translate("MainWindow", "Etat", nullptr));
        comboTri->setItemText(4, QCoreApplication::translate("MainWindow", "Date (recente)", nullptr));
        comboTri->setItemText(5, QCoreApplication::translate("MainWindow", "Date (ancienne)", nullptr));

        lblNbMissions->setText(QCoreApplication::translate("MainWindow", "0 mission(s) affichee(s)", nullptr));
        lblAlerte->setText(QString());
        lblStatsTitre->setText(QCoreApplication::translate("MainWindow", "Statistiques missions", nullptr));
        lblLegende->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
