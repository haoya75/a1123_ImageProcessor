#include "mainwindow.h"

#include <QApplication>
#include <QIcon>

/**
 * @brief 應用程式主進入點
 * @param argc 命令列參數數量
 * @param argv 命令列參數陣列
 * @return 應用程式結束時的狀態碼（0 代表正常結束）
 */
int main(int argc, char *argv[])
{
    // 建立 Qt GUI 應用程式核心物件，負責管理系統事件迴圈、全域樣式與視窗資源
    QApplication a(argc, argv);

    // 設定全應用程式預設視窗圖示（主視窗與設定視窗皆會自動套用）；
    // 需搭配 resources.qrc 內的 app.ico，若尚未加入資源檔此行會安全略過
    a.setWindowIcon(QIcon(QStringLiteral(":/app.ico")));

    // 建立並顯示主視窗
    MainWindow w;
    w.show();

    // 進入 Qt 主事件迴圈，持續處理滑鼠、鍵盤與介面重繪事件，直到所有視窗關閉為止
    return QApplication::exec();
}