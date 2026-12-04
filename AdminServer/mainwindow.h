#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlDatabase>
#include <QTcpServer>
#include <QTcpSocket>
#include <QStandardItemModel>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void setControlsEnabled(bool enabled);
    void setControlsEnabled2(bool enabled);

private slots:
    //void on_action_setting_triggered();

    void on_action_login_triggered();

    void on_action_usersetting_triggered();


    void on_pushButton_addadmin_clicked();

    void on_pushButton_deleteadmin_clicked();

    void on_pushButton_ensure_clicked();

    void on_action_manager_triggered();

    void on_action_count_triggered();

    void on_action_timesetting_triggered();

    void on_action_emhelp_triggered();

    void on_action_serversetting_triggered();

    void on_pushButton_refresh_clicked();

    void on_pushButton_save_clicked();

    void on_pushButton_default_clicked();

    void on_pushButton_editinfo_clicked();

    void on_pushButton_deleteinfo_clicked();

    void on_pushButton_search_clicked();

    void on_comboBox_status_currentTextChanged(const QString &arg1);

    void on_pushButton_editstatus_clicked();

    void on_pushButton_update_clicked();

    void on_pushButton_recount_clicked();

    void on_pushButton_export_clicked();

    void on_pushButton_del_clicked();

    void on_pushButton_checkout_clicked();

    void on_pushButton_exportinfo_clicked();

private:
    Ui::MainWindow *ui;
    QSqlDatabase sql;

    QTcpSocket *mSocket;
    QTcpServer *mServer;

    QByteArray m_recvBuf;   //接收缓冲
    int row = 0;
    QStandardItemModel *model;
    QStandardItemModel *model_clock;

    QTimer *timer;
    QTimer *timer2;
};
#endif // MAINWINDOW_H
