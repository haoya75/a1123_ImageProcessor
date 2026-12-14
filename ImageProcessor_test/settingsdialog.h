#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>

namespace Ui {
class SettingsDialog;
}

/**
 * @brief 應用程式設定對話框類別
 *
 * 以模態視窗（Modal Dialog）呈現應用程式設定項目，目前提供介面語言切換（繁體中文／英文）。
 * 視窗底部的「套用」與「取消」按鈕已於 settingsdialog.ui 分別連接至 accept() 與 reject()，
 * 主視窗僅在收到 QDialog::Accepted 時才套用使用者所選的新設定。
 */
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief 應用程式支援的介面語言列舉
     *
     * 列舉整數值直接對應 settingsdialog.ui 中 languageComboBox 的選項索引（index），
     * 並同步作為 QSettings 儲存本機語言偏好的數值依據。
     */
    enum class Language {
        TraditionalChinese = 0, ///< 繁體中文（ComboBox 第 0 項）
        English = 1             ///< 英文（ComboBox 第 1 項）
    };

    /**
     * @brief 建構設定對話框
     * @param currentLanguage 目前主視窗正在使用的語言，用於預設選中項目與顯示對話框文字
     * @param parent 父視窗指標（通常為 MainWindow，確保對話框置中顯示於主視窗上方）
     */
    explicit SettingsDialog(Language currentLanguage, QWidget *parent = nullptr);
    ~SettingsDialog();

    /**
     * @brief 取得使用者在下拉選單中所選擇的語言
     * @return 對應目前 languageComboBox 選取項目的 Language 列舉值
     */
    Language selectedLanguage() const;

private:
    /// 依傳入語言更新設定視窗自身的標題、標籤與按鈕文字
    void applyDialogLanguage(Language language);

    Ui::SettingsDialog *ui; ///< 指向由 settingsdialog.ui 自動生成的介面物件
};

#endif // SETTINGSDIALOG_H