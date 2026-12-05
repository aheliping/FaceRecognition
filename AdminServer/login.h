#ifndef LOGIN_H
#define LOGIN_H

#include <QDialog>
#include <QSqlDatabase>

namespace Ui {
class Login;
}

class Login : public QDialog
{
    Q_OBJECT

public:
    explicit Login(QWidget *parent = nullptr);
    ~Login();
    bool isLoginSuccess() const { return login_status; }

private slots:
    void on_pushButton_login_clicked();

    void on_pushButton_cancel_clicked();

signals:
    void loginSucceeded(bool status);

private:
    Ui::Login *ui;
    QSqlDatabase sql;
    bool login_status = false;
};

#endif // LOGIN_H
