#include "settingsdialog.h"
#include "ui_settingsdialog.h"

SettingsDialog::SettingsDialog(Language currentLanguage, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingsDialog)
{
    // 初始化 settingsdialog.ui 定義的所有元件與排版
    // 註：applyButton -> accept() 與 cancelButton -> reject() 已於 .ui 檔中連接完成
    ui->setupUi(this);

    // 將語言下拉選單預設對齊至主視窗目前正在使用的語言
    ui->languageComboBox->setCurrentIndex(static_cast<int>(currentLanguage));

    // 依目前語言顯示設定視窗本身的標題與按鈕文字，確保開啟當下語系與主視窗一致
    applyDialogLanguage(currentLanguage);
}

SettingsDialog::~SettingsDialog()
{
    // 釋放由 Qt Designer 生成的 UI 輔助物件
    delete ui;
}

SettingsDialog::Language SettingsDialog::selectedLanguage() const
{
    // 依下拉選單目前的索引值回傳對應語言（0 = 繁體中文，1 = 英文）
    return (ui->languageComboBox->currentIndex() == 1)
               ? Language::English
               : Language::TraditionalChinese;
}

void SettingsDialog::applyDialogLanguage(Language language)
{
    const bool isZh = (language == Language::TraditionalChinese);

    // 同步切換設定視窗標題、表單標籤與底部確認／取消按鈕文字
    setWindowTitle(isZh ? QStringLiteral("設定") : QStringLiteral("Settings"));
    ui->languageLabel->setText(isZh ? QStringLiteral("語言：") : QStringLiteral("Language:"));
    ui->applyButton->setText(isZh ? QStringLiteral("套用") : QStringLiteral("Apply"));
    ui->cancelButton->setText(isZh ? QStringLiteral("取消") : QStringLiteral("Cancel"));
}