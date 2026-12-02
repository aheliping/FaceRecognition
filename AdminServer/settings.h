#ifndef SETTINGS_H
#define SETTINGS_H

#include <QDialog>
#include <QTcpSocket>
#include <QTcpServer>

namespace Ui {
class Settings;
}

class Settings : public QDialog
{
    Q_OBJECT

public:
    explicit Settings(QWidget *parent = nullptr);
    ~Settings();
    bool isSetted() const { return status; }

private slots:
    void on_pushButton_ok_clicked();

    void on_pushButton_cancel_clicked();

signals:
    void loginSucceeded(bool status);
    void comfirm(const QHostAddress &ip,const quint16 &port);

private:
    Ui::Settings *ui;
    QTcpSocket *mSocket;
    QTcpServer *mServer;
    bool status;

};

#endif // SETTINGS_H
