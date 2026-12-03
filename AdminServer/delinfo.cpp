#include "delinfo.h"
#include "ui_delinfo.h"

#include <QSqlQuery>
#include <QMessageBox>

Delinfo::Delinfo(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Delinfo)
{
    ui->setupUi(this);
    database = QSqlDatabase::addDatabase("QSQLITE");
    database.setDatabaseName("admin.dat");
    if(!database.open())
    {
        qDebug()<<"数据库打开失败";
        return ;
    }
}

Delinfo::~Delinfo()
{
    delete ui;
}

void Delinfo::on_pushButton_deli_clicked()
{
    if(ui->lineEdit->text().isEmpty())
    {
        QMessageBox::warning(this,"提示","请输入要删除的工号",QMessageBox::Ok);
        return ;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,"确认删除",
        QString("确定要删除 user_id 为 %1 的员工信息吗？").arg(ui->lineEdit->text()),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if(reply != QMessageBox::Yes)
    {
        return ;
    }

    QString str = QString("DELETE FROM STAFF_INFO WHERE user_id = %1").arg(ui->lineEdit->text());
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug()<<"删除失败";
        return ;
    }
    QMessageBox::information(this,"提示","删除成功",QMessageBox::Ok);
    this->accept();
}


void Delinfo::on_pushButton_canceldel_clicked()
{
    this->hide();
}

