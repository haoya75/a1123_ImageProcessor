/********************************************************************************
** Form generated from reading UI file 'backgrounddialog.ui'
**
** Created by: Qt User Interface Compiler version 6.11.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_BACKGROUNDDIALOG_H
#define UI_BACKGROUNDDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_BackgroundDialog
{
public:
    QVBoxLayout *mainLayout;
    QTabWidget *tabWidget;
    QWidget *presetPage;
    QVBoxLayout *presetLayout;
    QLabel *presetPromptLabel;
    QComboBox *presetCombo;
    QLabel *presetInfoLabel;
    QSpacerItem *presetBottomSpacer;
    QWidget *customPage;
    QVBoxLayout *customLayout;
    QRadioButton *customSizeRadio;
    QHBoxLayout *sizeRowLayout;
    QSpacerItem *sizeLeftSpacer;
    QLabel *widthTitleLabel;
    QSpinBox *widthSpin;
    QLabel *heightTitleLabel;
    QSpinBox *heightSpin;
    QSpacerItem *sizeRightSpacer;
    QRadioButton *customRatioRadio;
    QHBoxLayout *ratioRowLayout;
    QSpacerItem *ratioLeftSpacer;
    QLabel *ratioTitleLabel;
    QDoubleSpinBox *ratioWSpin;
    QLabel *ratioColonLabel;
    QDoubleSpinBox *ratioHSpin;
    QLabel *ratioBaseTitleLabel;
    QSpinBox *ratioBaseWidthSpin;
    QLabel *ratioComputedLabel;
    QSpacerItem *customBottomSpacer;
    QWidget *imagePage;
    QVBoxLayout *imageLayout;
    QLabel *imageDropPreviewLabel;
    QHBoxLayout *imageBtnRowLayout;
    QPushButton *browseImageButton;
    QLabel *imagePathInfoLabel;
    QGroupBox *colorGroupBox;
    QHBoxLayout *colorRowLayout;
    QComboBox *colorCombo;
    QLabel *colorSwatchLabel;
    QPushButton *customColorButton;
    QHBoxLayout *bottomRowLayout;
    QSpacerItem *bottomLeftSpacer;
    QPushButton *cancelButton;
    QPushButton *okButton;

    void setupUi(QDialog *BackgroundDialog)
    {
        if (BackgroundDialog->objectName().isEmpty())
            BackgroundDialog->setObjectName("BackgroundDialog");
        BackgroundDialog->resize(480, 420);
        BackgroundDialog->setMinimumSize(QSize(460, 400));
        BackgroundDialog->setAcceptDrops(true);
        BackgroundDialog->setStyleSheet(QString::fromUtf8("QDialog { background-color: #252526; color: #e0e0e0; }\n"
"QTabWidget::pane { border: 1px solid #3c3c3c; background-color: #252526; border-radius: 6px; }\n"
"QTabBar::tab { background-color: #2d2d30; color: #cccccc; border: 1px solid #3c3c3c; padding: 6px 12px; border-top-left-radius: 6px; border-top-right-radius: 6px; }\n"
"QTabBar::tab:selected { background-color: #3e3e44; color: #ffffff; border-bottom-color: #252526; }\n"
"QGroupBox { border: 1px solid #3c3c3c; border-radius: 6px; margin-top: 8px; padding-top: 10px; color: #e0e0e0; }\n"
"QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }\n"
"QComboBox, QSpinBox, QDoubleSpinBox { background-color: #1e1e1e; color: #ffffff; border: 1px solid #4e4e52; border-radius: 4px; padding: 4px 6px; }\n"
"QPushButton { background-color: #3a3a3d; color: #ffffff; border: 1px solid #4e4e52; border-radius: 6px; padding: 5px 12px; }\n"
"QPushButton:hover { background-color: #505054; }\n"
"QPushButton:disabled { background-color: #2e2e30; color: #777777"
                        "; }\n"
"QRadioButton { color: #e0e0e0; }"));
        mainLayout = new QVBoxLayout(BackgroundDialog);
        mainLayout->setSpacing(12);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(14, 14, 14, 14);
        tabWidget = new QTabWidget(BackgroundDialog);
        tabWidget->setObjectName("tabWidget");
        presetPage = new QWidget();
        presetPage->setObjectName("presetPage");
        presetLayout = new QVBoxLayout(presetPage);
        presetLayout->setSpacing(10);
        presetLayout->setObjectName("presetLayout");
        presetLayout->setContentsMargins(12, 12, 12, 12);
        presetPromptLabel = new QLabel(presetPage);
        presetPromptLabel->setObjectName("presetPromptLabel");

        presetLayout->addWidget(presetPromptLabel);

        presetCombo = new QComboBox(presetPage);
        presetCombo->setObjectName("presetCombo");

        presetLayout->addWidget(presetCombo);

        presetInfoLabel = new QLabel(presetPage);
        presetInfoLabel->setObjectName("presetInfoLabel");
        presetInfoLabel->setStyleSheet(QString::fromUtf8("color: #b8b8be; font-size: 12px;"));

        presetLayout->addWidget(presetInfoLabel);

        presetBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        presetLayout->addItem(presetBottomSpacer);

        tabWidget->addTab(presetPage, QString());
        customPage = new QWidget();
        customPage->setObjectName("customPage");
        customLayout = new QVBoxLayout(customPage);
        customLayout->setSpacing(10);
        customLayout->setObjectName("customLayout");
        customLayout->setContentsMargins(12, 12, 12, 12);
        customSizeRadio = new QRadioButton(customPage);
        customSizeRadio->setObjectName("customSizeRadio");
        customSizeRadio->setChecked(true);

        customLayout->addWidget(customSizeRadio);

        sizeRowLayout = new QHBoxLayout();
        sizeRowLayout->setObjectName("sizeRowLayout");
        sizeLeftSpacer = new QSpacerItem(20, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        sizeRowLayout->addItem(sizeLeftSpacer);

        widthTitleLabel = new QLabel(customPage);
        widthTitleLabel->setObjectName("widthTitleLabel");

        sizeRowLayout->addWidget(widthTitleLabel);

        widthSpin = new QSpinBox(customPage);
        widthSpin->setObjectName("widthSpin");
        widthSpin->setMinimum(1);
        widthSpin->setMaximum(16384);
        widthSpin->setValue(1920);

        sizeRowLayout->addWidget(widthSpin);

        heightTitleLabel = new QLabel(customPage);
        heightTitleLabel->setObjectName("heightTitleLabel");

        sizeRowLayout->addWidget(heightTitleLabel);

        heightSpin = new QSpinBox(customPage);
        heightSpin->setObjectName("heightSpin");
        heightSpin->setMinimum(1);
        heightSpin->setMaximum(16384);
        heightSpin->setValue(1080);

        sizeRowLayout->addWidget(heightSpin);

        sizeRightSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        sizeRowLayout->addItem(sizeRightSpacer);


        customLayout->addLayout(sizeRowLayout);

        customRatioRadio = new QRadioButton(customPage);
        customRatioRadio->setObjectName("customRatioRadio");

        customLayout->addWidget(customRatioRadio);

        ratioRowLayout = new QHBoxLayout();
        ratioRowLayout->setObjectName("ratioRowLayout");
        ratioLeftSpacer = new QSpacerItem(20, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        ratioRowLayout->addItem(ratioLeftSpacer);

        ratioTitleLabel = new QLabel(customPage);
        ratioTitleLabel->setObjectName("ratioTitleLabel");

        ratioRowLayout->addWidget(ratioTitleLabel);

        ratioWSpin = new QDoubleSpinBox(customPage);
        ratioWSpin->setObjectName("ratioWSpin");
        ratioWSpin->setMinimum(0.100000000000000);
        ratioWSpin->setMaximum(1000.000000000000000);
        ratioWSpin->setValue(16.000000000000000);

        ratioRowLayout->addWidget(ratioWSpin);

        ratioColonLabel = new QLabel(customPage);
        ratioColonLabel->setObjectName("ratioColonLabel");

        ratioRowLayout->addWidget(ratioColonLabel);

        ratioHSpin = new QDoubleSpinBox(customPage);
        ratioHSpin->setObjectName("ratioHSpin");
        ratioHSpin->setMinimum(0.100000000000000);
        ratioHSpin->setMaximum(1000.000000000000000);
        ratioHSpin->setValue(9.000000000000000);

        ratioRowLayout->addWidget(ratioHSpin);

        ratioBaseTitleLabel = new QLabel(customPage);
        ratioBaseTitleLabel->setObjectName("ratioBaseTitleLabel");

        ratioRowLayout->addWidget(ratioBaseTitleLabel);

        ratioBaseWidthSpin = new QSpinBox(customPage);
        ratioBaseWidthSpin->setObjectName("ratioBaseWidthSpin");
        ratioBaseWidthSpin->setMinimum(16);
        ratioBaseWidthSpin->setMaximum(16384);
        ratioBaseWidthSpin->setValue(1920);

        ratioRowLayout->addWidget(ratioBaseWidthSpin);


        customLayout->addLayout(ratioRowLayout);

        ratioComputedLabel = new QLabel(customPage);
        ratioComputedLabel->setObjectName("ratioComputedLabel");
        ratioComputedLabel->setStyleSheet(QString::fromUtf8("color: #b8b8be; font-size: 12px; padding-left: 20px;"));

        customLayout->addWidget(ratioComputedLabel);

        customBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        customLayout->addItem(customBottomSpacer);

        tabWidget->addTab(customPage, QString());
        imagePage = new QWidget();
        imagePage->setObjectName("imagePage");
        imageLayout = new QVBoxLayout(imagePage);
        imageLayout->setSpacing(8);
        imageLayout->setObjectName("imageLayout");
        imageLayout->setContentsMargins(12, 12, 12, 12);
        imageDropPreviewLabel = new QLabel(imagePage);
        imageDropPreviewLabel->setObjectName("imageDropPreviewLabel");
        imageDropPreviewLabel->setMinimumSize(QSize(0, 150));
        imageDropPreviewLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    background-color: #1e1e1e;\n"
"    border: 2px dashed #6c6c74;\n"
"    border-radius: 8px;\n"
"    color: #b8b8be;\n"
"    padding: 8px;\n"
"}"));
        imageDropPreviewLabel->setAlignment(Qt::AlignCenter);

        imageLayout->addWidget(imageDropPreviewLabel);

        imageBtnRowLayout = new QHBoxLayout();
        imageBtnRowLayout->setObjectName("imageBtnRowLayout");
        browseImageButton = new QPushButton(imagePage);
        browseImageButton->setObjectName("browseImageButton");

        imageBtnRowLayout->addWidget(browseImageButton);

        imagePathInfoLabel = new QLabel(imagePage);
        imagePathInfoLabel->setObjectName("imagePathInfoLabel");
        QSizePolicy sizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Preferred);
        sizePolicy.setHorizontalStretch(1);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(imagePathInfoLabel->sizePolicy().hasHeightForWidth());
        imagePathInfoLabel->setSizePolicy(sizePolicy);
        imagePathInfoLabel->setStyleSheet(QString::fromUtf8("color: #b8b8be; font-size: 12px;"));
        imagePathInfoLabel->setWordWrap(true);

        imageBtnRowLayout->addWidget(imagePathInfoLabel);


        imageLayout->addLayout(imageBtnRowLayout);

        tabWidget->addTab(imagePage, QString());

        mainLayout->addWidget(tabWidget);

        colorGroupBox = new QGroupBox(BackgroundDialog);
        colorGroupBox->setObjectName("colorGroupBox");
        colorRowLayout = new QHBoxLayout(colorGroupBox);
        colorRowLayout->setObjectName("colorRowLayout");
        colorCombo = new QComboBox(colorGroupBox);
        colorCombo->setObjectName("colorCombo");
        QSizePolicy sizePolicy1(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Fixed);
        sizePolicy1.setHorizontalStretch(1);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(colorCombo->sizePolicy().hasHeightForWidth());
        colorCombo->setSizePolicy(sizePolicy1);

        colorRowLayout->addWidget(colorCombo);

        colorSwatchLabel = new QLabel(colorGroupBox);
        colorSwatchLabel->setObjectName("colorSwatchLabel");
        colorSwatchLabel->setMinimumSize(QSize(22, 22));
        colorSwatchLabel->setMaximumSize(QSize(22, 22));

        colorRowLayout->addWidget(colorSwatchLabel);

        customColorButton = new QPushButton(colorGroupBox);
        customColorButton->setObjectName("customColorButton");
        customColorButton->setEnabled(false);

        colorRowLayout->addWidget(customColorButton);


        mainLayout->addWidget(colorGroupBox);

        bottomRowLayout = new QHBoxLayout();
        bottomRowLayout->setObjectName("bottomRowLayout");
        bottomLeftSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        bottomRowLayout->addItem(bottomLeftSpacer);

        cancelButton = new QPushButton(BackgroundDialog);
        cancelButton->setObjectName("cancelButton");

        bottomRowLayout->addWidget(cancelButton);

        okButton = new QPushButton(BackgroundDialog);
        okButton->setObjectName("okButton");

        bottomRowLayout->addWidget(okButton);


        mainLayout->addLayout(bottomRowLayout);


        retranslateUi(BackgroundDialog);

        tabWidget->setCurrentIndex(0);
        okButton->setDefault(true);


        QMetaObject::connectSlotsByName(BackgroundDialog);
    } // setupUi

    void retranslateUi(QDialog *BackgroundDialog)
    {
        BackgroundDialog->setWindowTitle(QCoreApplication::translate("BackgroundDialog", "\346\226\260\345\242\236\350\203\214\346\231\257", nullptr));
        presetPromptLabel->setText(QCoreApplication::translate("BackgroundDialog", "\351\201\270\346\223\207\345\270\270\347\224\250\345\260\272\345\257\270\357\274\217\346\257\224\344\276\213\351\240\220\350\250\255\357\274\232", nullptr));
        presetInfoLabel->setText(QString());
        tabWidget->setTabText(tabWidget->indexOf(presetPage), QCoreApplication::translate("BackgroundDialog", "\345\270\270\347\224\250\350\203\214\346\231\257", nullptr));
        customSizeRadio->setText(QCoreApplication::translate("BackgroundDialog", "\350\207\252\350\250\202\345\203\217\347\264\240\345\244\247\345\260\217\357\274\210\345\257\254 x \351\253\230\357\274\211", nullptr));
        widthTitleLabel->setText(QCoreApplication::translate("BackgroundDialog", "\345\257\254\345\272\246\357\274\232", nullptr));
        widthSpin->setSuffix(QCoreApplication::translate("BackgroundDialog", " px", nullptr));
        heightTitleLabel->setText(QCoreApplication::translate("BackgroundDialog", "\351\253\230\345\272\246\357\274\232", nullptr));
        heightSpin->setSuffix(QCoreApplication::translate("BackgroundDialog", " px", nullptr));
        customRatioRadio->setText(QCoreApplication::translate("BackgroundDialog", "\350\207\252\350\250\202\346\257\224\344\276\213\357\274\210\344\276\235\346\257\224\344\276\213\350\210\207\345\237\272\346\272\226\345\257\254\345\272\246\346\217\233\347\256\227\357\274\211", nullptr));
        ratioTitleLabel->setText(QCoreApplication::translate("BackgroundDialog", "\346\257\224\344\276\213\357\274\232", nullptr));
        ratioColonLabel->setText(QCoreApplication::translate("BackgroundDialog", ":", nullptr));
        ratioBaseTitleLabel->setText(QCoreApplication::translate("BackgroundDialog", "\345\237\272\346\272\226\345\257\254\357\274\232", nullptr));
        ratioBaseWidthSpin->setSuffix(QCoreApplication::translate("BackgroundDialog", " px", nullptr));
        ratioComputedLabel->setText(QString());
        tabWidget->setTabText(tabWidget->indexOf(customPage), QCoreApplication::translate("BackgroundDialog", "\350\207\252\350\250\202\345\244\247\345\260\217\357\274\217\346\257\224\344\276\213", nullptr));
        imageDropPreviewLabel->setText(QCoreApplication::translate("BackgroundDialog", "\345\260\207\345\234\226\347\211\207\346\213\226\346\233\263\350\207\263\346\255\244\350\246\226\347\252\227\n"
"\346\210\226\351\273\236\346\223\212\344\270\213\346\226\271\346\214\211\351\210\225\351\201\270\346\223\207\345\234\226\347\211\207\346\252\224\346\241\210", nullptr));
        browseImageButton->setText(QCoreApplication::translate("BackgroundDialog", "\351\201\270\346\223\207\345\234\226\347\211\207\346\252\224\346\241\210...", nullptr));
        imagePathInfoLabel->setText(QCoreApplication::translate("BackgroundDialog", "\345\260\232\346\234\252\351\201\270\346\223\207\345\234\226\347\211\207", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(imagePage), QCoreApplication::translate("BackgroundDialog", "\345\234\226\347\211\207\346\252\224\346\241\210", nullptr));
        colorGroupBox->setTitle(QCoreApplication::translate("BackgroundDialog", "\347\225\253\345\270\203\345\272\225\350\211\262\357\274\210\351\235\236\345\234\226\347\211\207\350\203\214\346\231\257\351\201\251\347\224\250\357\274\211", nullptr));
        colorSwatchLabel->setText(QString());
        customColorButton->setText(QCoreApplication::translate("BackgroundDialog", "\351\201\270\350\211\262", nullptr));
        cancelButton->setText(QCoreApplication::translate("BackgroundDialog", "\345\217\226\346\266\210", nullptr));
        okButton->setText(QCoreApplication::translate("BackgroundDialog", "\345\245\227\347\224\250\350\203\214\346\231\257", nullptr));
    } // retranslateUi

};

namespace Ui {
    class BackgroundDialog: public Ui_BackgroundDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_BACKGROUNDDIALOG_H
