#include "editinfo.h"
#include "ui_editinfo.h"

#include <QSqlQuery>
#include <QMessageBox>
#include <QSqlError>

Editinfo::Editinfo(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Editinfo)
{
    ui->setupUi(this);


    QObject::connect(ui->comboBox_edepartment,&QComboBox::currentIndexChanged,this,[this](int index){
        ui->comboBox_eposition->clear();
        switch(index)
        {
        case 1:
            ui->comboBox_eposition->addItems({"人事经理","招聘专员","人事助理"});
            break;
        case 2:
            ui->comboBox_eposition->addItems({"测试主管","软件测试工程师","测试助理","硬件测试工程师"});
            break;
        case 3:
            ui->comboBox_eposition->addItems({"采购主管","采购专员","供应商管理专员"});
            break;
        case 4:
            ui->comboBox_eposition->addItems({"研发经理","C/C++开发工程师","嵌入式开发工程师","Linux开发工程师"});
            break;
        case 5:
            ui->comboBox_eposition->addItems({"计划主管","生产计划员","PMC专员"});
            break;
        default:
            break;
        }
    });
    sql = QSqlDatabase::addDatabase("QSQLITE");
    sql.setDatabaseName("C:/hlp_code/8.QT-pro/FaceRecognition/database/admin.dat");
    if(!sql.open())
    {
        qDebug()<<"数据库打开失败";
        return ;
    }

}

Editinfo::~Editinfo()
{
    delete ui;
}

void Editinfo::on_pushButton_saveedit_clicked()
{
    QString str;
    if(ui->checkBox_name->isChecked() && !ui->checkBox_sex->isChecked() && !ui->checkBox_departpos->isChecked() && !ui->checkBox_phone->isChecked())  //姓名
    {
        if(!ui->lineEdit_ename->text().isEmpty())
        {
            str = QString("UPDATE STAFF_INFO SET username = '%1' WHERE userid = '%2'")
            .arg(ui->lineEdit_ename->text()).arg(ui->lineEdit_eSN->text());
        }
        else
        {
            QMessageBox::warning(this,"提示","未输入姓名",QMessageBox::Ok);
            return ;
        }
    }

    else if(!ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && !ui->checkBox_departpos->isChecked() && !ui->checkBox_phone->isChecked())  //性别
    {
        if(ui->comboBox_esex->currentText() != "-")
        {
            str = QString("UPDATE STAFF_INFO SET sex = '%1' WHERE userid = '%2'")
            .arg(ui->comboBox_esex->currentText()).arg(ui->lineEdit_eSN->text());
        }
        else
        {
            QMessageBox::warning(this,"提示","暂未选择性别",QMessageBox::Ok);
            return ;
        }
    }

    else if(!ui->checkBox_name->isChecked() && !ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && !ui->checkBox_phone->isChecked())  //部门
    {
        if(ui->comboBox_edepartment->currentText() != "-")
        {
            str = QString("UPDATE STAFF_INFO SET department = '%1',position = '%2' WHERE userid = '%3'")
            .arg(ui->comboBox_edepartment->currentText()).arg(ui->comboBox_eposition->currentText()).arg(ui->lineEdit_eSN->text());
        }
        else
        {
            QMessageBox::warning(this,"提示","暂未选择部门和职位",QMessageBox::Ok);
            return ;
        }
    }

    else if(!ui->checkBox_name->isChecked() && !ui->checkBox_sex->isChecked() && !ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())  //电话
    {
        if(!ui->lineEdit_ephone->text().isEmpty())
        {
            str = QString("UPDATE STAFF_INFO SET phone = '%1' WHERE userid = '%2'")
                    .arg(ui->lineEdit_ephone->text()).arg(ui->lineEdit_eSN->text());
        }
        else
        {
            QMessageBox::warning(this,"提示","电话未填写",QMessageBox::Ok);
            return ;
        }
    }
    else if(ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && !ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET username = '%1', sex = '%2' WHERE userid = '%3'")
        .arg(ui->lineEdit_ename->text())
            .arg(ui->comboBox_esex->currentText())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(ui->checkBox_name->isChecked() && !ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && !ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET username = '%1', department = '%2', position = '%3' WHERE userid = '%4'")
        .arg(ui->lineEdit_ename->text())
            .arg(ui->comboBox_edepartment->currentText())
            .arg(ui->comboBox_eposition->currentText())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(ui->checkBox_name->isChecked() && !ui->checkBox_sex->isChecked() && !ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET username = '%1', phone = '%2' WHERE userid = '%3'")
        .arg(ui->lineEdit_ename->text())
            .arg(ui->lineEdit_ephone->text())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(!ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && !ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET sex = '%1', department = '%2', position = '%3' WHERE userid = '%4'")
        .arg(ui->comboBox_esex->currentText())
            .arg(ui->comboBox_edepartment->currentText())
            .arg(ui->comboBox_eposition->currentText())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(!ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && !ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET sex = '%1', phone = '%2' WHERE userid = '%3'")
        .arg(ui->comboBox_esex->currentText())
            .arg(ui->lineEdit_ephone->text())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(!ui->checkBox_name->isChecked() && !ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET department = '%1', position = '%2', phone = '%3' WHERE userid = '%4'")
        .arg(ui->comboBox_edepartment->currentText())
            .arg(ui->comboBox_eposition->currentText())
            .arg(ui->lineEdit_ephone->text())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && !ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET username = '%1', sex = '%2', department = '%3', position = '%4' WHERE userid = '%5'")
        .arg(ui->lineEdit_ename->text())
            .arg(ui->comboBox_esex->currentText())
            .arg(ui->comboBox_edepartment->currentText())
            .arg(ui->comboBox_eposition->currentText())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && !ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET username = '%1', sex = '%2', phone = '%3' WHERE userid = '%4'")
        .arg(ui->lineEdit_ename->text())
            .arg(ui->comboBox_esex->currentText())
            .arg(ui->lineEdit_ephone->text())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(ui->checkBox_name->isChecked() && !ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET username = '%1', department = '%2', position = '%3', phone = '%4' WHERE userid = '%5'")
        .arg(ui->lineEdit_ename->text())
            .arg(ui->comboBox_edepartment->currentText())
            .arg(ui->comboBox_eposition->currentText())
            .arg(ui->lineEdit_ephone->text())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(!ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET sex = '%1', department = '%2', position = '%3', phone = '%4' WHERE userid = '%5'")
        .arg(ui->comboBox_esex->currentText())
            .arg(ui->comboBox_edepartment->currentText())
            .arg(ui->comboBox_eposition->currentText())
            .arg(ui->lineEdit_ephone->text())
            .arg(ui->lineEdit_eSN->text());
    }
    else if(ui->checkBox_name->isChecked() && ui->checkBox_sex->isChecked() && ui->checkBox_departpos->isChecked() && ui->checkBox_phone->isChecked())
    {
        str = QString("UPDATE STAFF_INFO SET username = '%1', sex = '%2', department = '%3', position = '%4', phone = '%5' WHERE userid = '%6'")
        .arg(ui->lineEdit_ename->text())
            .arg(ui->comboBox_esex->currentText())
            .arg(ui->comboBox_edepartment->currentText())
            .arg(ui->comboBox_eposition->currentText())
            .arg(ui->lineEdit_ephone->text())
            .arg(ui->lineEdit_eSN->text());
    }
    else
    {
        QMessageBox::warning(this,"提示","未更新",QMessageBox::Ok);
    }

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

void Editinfo::on_pushButton_canceledit_clicked()
{
    this->hide();
}

