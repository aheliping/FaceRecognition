#ifndef DELINFO_H
#define DELINFO_H

#include <QDialog>
#include <QSqlDatabase>
#include <QFile>
#include <QSqlError>
#include <QDebug>
#include <seeta/FaceDatabase.h>

namespace Ui {
class Delinfo;
}

class Delinfo : public QDialog
{
    Q_OBJECT

public:
    explicit Delinfo(QWidget *parent = nullptr);
    ~Delinfo();

private slots:
    void on_pushButton_deli_clicked();

    void on_pushButton_canceldel_clicked();

private:
    Ui::Delinfo *ui;
    QSqlDatabase database;
};

#endif // DELINFO_H
