#ifndef CONNECTION_H
#define CONNECTION_H

#include <QDialog>
#include <QHostAddress>


namespace Ui {
class connection;
}

class connection : public QDialog
{
    Q_OBJECT

public:
    explicit connection(QWidget *parent = nullptr);
    ~connection();
signals:
    void comfirm(const QHostAddress &ip,quint16 port);

private slots:
    void on_pushButton_connectto_clicked();

    void on_pushButton_cancelonn_clicked();

private:
    Ui::connection *ui;


};

#endif // CONNECTION_H
