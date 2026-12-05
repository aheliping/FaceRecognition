#include "editpro.h"
#include "ui_editpro.h"

#include <QDebug>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>

Editpro::Editpro(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Editpro)
{
    ui->setupUi(this);
    database = QSqlDatabase::addDatabase("QSQLITE");
    database.setDatabaseName("C:/hlp_code/8.QT-pro/FaceRecognition/database/admin.dat");
    if(!database.open())
    {
        qDebug()<<"数据库打开失败";
        return ;
    }
}

Editpro::~Editpro()
{
    delete ui;
}

void Editpro::on_pushButton_yes_clicked()
{
    QString str = QString("UPDATE QUESTION_SHEET SET status = '%1' WHERE id = %2").arg(ui->comboBox_edit->currentText()).arg(ui->lineEdit_no->text());
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<< "错误信息" << query.lastError().text();
        return ;
    }
    QMessageBox::information(this,"提示","更新成功",QMessageBox::Ok);
    this->accept();
}


void Editpro::on_pushButton_cancel_clicked()
{
    this->hide();
}

