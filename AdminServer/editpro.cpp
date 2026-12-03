#include "editpro.h"
#include "ui_editpro.h"

#include <QDebug>
#include <QMessageBox>
#include <QSqlQuery>

Editpro::Editpro(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Editpro)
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
        QMessageBox::warning(this,"提示","更新失败",QMessageBox::Ok);
        return ;
    }
    this->accept();
}


void Editpro::on_pushButton_cancel_clicked()
{
    this->hide();
}

