#include "login.h"
#include "ui_login.h"

#include <QMessageBox>
#include <QSqlQuery>
#include <QCryptographicHash>
#include <QDebug>
#include <QSqlError>

Login::Login(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Login)
{
    ui->setupUi(this);
    //添加数据库驱动
    sql = QSqlDatabase::addDatabase("QSQLITE");
    //设置数据库路径名
    sql.setDatabaseName("C:/hlp_code/8.QT-pro/FaceRecognition/database/admin.dat");

    if(!sql.open())
    {
        qDebug()<<sql.lastError();
    }
    //打开数据库成功
    if(sql.open())
    {
        QString sql_create = QString("CREATE TABLE IF NOT EXISTS ADMIN_INFO(username text unique,password text)");
        QSqlQuery query_create;
        if(query_create.exec(sql_create))   //创建成功
        {
            //查询当前表中信息，如果为空，则插入一条管理员账号密码，以Md5加密的方式
            QString sql_query = QString("SELECT * FROM ADMIN_INFO");
            QSqlQuery query_query;  //查询
            if(query_query.exec(sql_query) && !query_query.next())
            {
                QCryptographicHash hash(QCryptographicHash::Md5);

                QString username = "admin";
                QString password = "admin123";
                hash.addData(password.toUtf8());    //添加要加密的数据
                password = hash.result().toHex();   //添加加密结果

                QString sql_insert = QString("INSERT INTO ADMIN_INFO VALUES('%1','%2')")
                                            .arg(username).arg(password);

                QSqlQuery query_insert;
                if(query_insert.exec(sql_insert))
                {
                    qDebug()<<"管理员密码已生成";
                }
            }
        }
        else
        {
            qDebug() << "sql执行失败";
            qDebug() << "错误sql语句" << sql_create;
            qDebug()<< "错误信息" << query_create.lastError().text();
        }
    }
    else
    {
        qDebug() << "数据库打开失败,错误信息" << sql.lastError().text();
    }
}

Login::~Login()
{
    sql.close();    //关闭数据库
    delete ui;
}

void Login::on_pushButton_login_clicked()
{
    QCryptographicHash hash(QCryptographicHash::Md5);
    QString password = QString(ui->lineEdit_password->text());
    hash.addData(password.toUtf8());
    password = hash.result().toHex();

    if(ui->lineEdit_account->text().isEmpty() || ui->lineEdit_password->text().isEmpty())
    {
        QMessageBox::warning(this,"提示","账号密码不能为空",QMessageBox::Ok);
        return ;
    }

    QString str = QString("SELECT * FROM ADMIN_INFO WHERE username = '%1' and password = '%2'")
                      .arg(ui->lineEdit_account->text())
                      .arg(password);
    QSqlQuery query;
    if(!query.exec(str)) //查询到了就判断和数据库中的信息是否一致
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<< "错误信息" << query.lastError().text();
        return ;
    }
    if(query.next())
    {
        QMessageBox::information(this,"提示","登录成功",QMessageBox::Ok);
        this->accept();
        login_status = true;
        emit loginSucceeded(login_status);
    }
    else
    {
        QMessageBox::warning(this,"提示","登录失败，用户名/密码错误，请重新输入",QMessageBox::Ok | QMessageBox::No);
        ui->lineEdit_account->clear();
        ui->lineEdit_password->clear();
        login_status = false;
    }
}

void Login::on_pushButton_cancel_clicked()
{
    hide();
}

