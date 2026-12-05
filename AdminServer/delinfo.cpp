#include "delinfo.h"
#include "ui_delinfo.h"

#include <QSqlQuery>
#include <QMessageBox>
static const char *FACE_DB_PATH = "C:/hlp_code/8.QT-pro/FaceRecognition/faces.db";

static const char *FR_MODEL_PATH = "C:/SeetaFace/bin/model/fr_2_10.dat";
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
    QString str_select = QString("SELECT face_id,image FROM STAFF_INFO WHERE userid = '%1'").arg(ui->lineEdit->text());
    QSqlQuery query_select;
    if(!query_select.exec(str_select))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str_select;
        qDebug()<< "错误信息" << query_select.lastError().text();
        return ;
    }
    if(!query_select.next())
    {
        QMessageBox::warning(this,"提示","未找到该工号",QMessageBox::Ok);
        return ;
    }

    int faceId = query_select.value(0).toInt();
    QString imagePath = query_select.value(1).toString();

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,"确认删除",
        QString("确定要删除 user_id 为 %1 的员工信息吗？").arg(ui->lineEdit->text()),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if(reply != QMessageBox::Yes)
    {
        return ;
    }

    if(faceId >= 0)
    {
        try
        {
            seeta::ModelSetting frModel(FR_MODEL_PATH, SEETA_DEVICE_AUTO);
            seeta::FaceDatabase faceDb(frModel);

            if (!faceDb.Load(FACE_DB_PATH))
            {
                QMessageBox::warning(this, "提示", "人脸库加载失败", QMessageBox::Ok);
                return;
            }

            int ret = faceDb.Delete(faceId);
            if (ret <= 0)
            {
                qDebug() << "人脸库中没有该 face_id:" << faceId;
                return ;
            }

            if (!faceDb.Save(FACE_DB_PATH))
            {
                QMessageBox::warning(this, "提示", "人脸库保存失败", QMessageBox::Ok);
                return;
            }
        }
        catch (const std::exception &e)
        {
            QMessageBox::warning(this, "提示",
                                 QString("人脸库操作失败：%1").arg(e.what()),
                                 QMessageBox::Ok);
            return;
        }
    }

    //更新该员工信息记录
    QString str = QString("UPDATE STAFF_INFO SET face_id = %1,status = '%2' WHERE userid = '%3'")
                        .arg(-1).arg("已离职").arg(ui->lineEdit->text());
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<< "更新员工信息失败,错误信息" << query.lastError().text();
        return ;
    }
    if (!imagePath.isEmpty())
    {
        QFile::remove(imagePath);
    }

    this->accept();
}


void Delinfo::on_pushButton_canceldel_clicked()
{
    this->hide();
}

