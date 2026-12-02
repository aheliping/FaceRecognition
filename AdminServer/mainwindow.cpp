#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "settings.h"
#include "login.h"

#include <QMessageBox>
#include <QSqlQuery>
#include <QCryptographicHash>
#include <QDebug>
#include <QSqlError>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->stackedWidget->setCurrentIndex(0);
    model = new QStandardItemModel(0,3,this);    //设置0行3列
    model->setHorizontalHeaderLabels({"时间","姓名","部门","问题类型","问题描述"});    //设置表头标签
    ui->tableView->setModel(model);    //为tableview设置model
    ui->tableView->verticalHeader()->setVisible(false);    //隐藏左侧行数
    QHeaderView *header = ui->tableView->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Stretch);

    //添加数据库驱动
    sql = QSqlDatabase::addDatabase("QSQLITE");
    //设置数据库路径名
    sql.setDatabaseName("admin.dat");

    if(!sql.open())
    {
        qDebug()<<sql.lastError();
    }
    //打开数据库成功
    if(sql.open())
    {
        //管理员表
        QString sql_create = QString("CREATE TABLE IF NOT EXISTS ADMIN_INFO(username text unique,password text)");
        //员工信息表
        QString sql_create2 = QString("CREATE TABLE IF NOT EXISTS STAFF_INFO(face_id int unique,userid text unique,username text,sex text,"
                                      "department text,position text,phone text unique,status text,image text)");//创建员工信息表
        //考勤表
        QString sql_create3 = QString("CREATE TABLE IF NOT EXISTS TIME_SHEET(start_time text,end_time text)");
        //工作时间表
        QString sql_create4 = QString("CREATE TABLE IF NOT EXISTS TIME_SET(id int,work_start time,work_end time,interval int)");

        QSqlQuery query_create;
        if(query_create.exec(sql_create))   //创建成功
        {
            //查询当前表中信息，如果为空，则插入一条管理员账号密码，以Md5加密的方式
            QString sql_query = QString("SELECT * FROM ADMIN_INFO");
            QSqlQuery query;  //查询
            if(query.exec(sql_query) && !query.next())
            {
                QCryptographicHash hash(QCryptographicHash::Md5);

                QString username = "admin";
                QString password = "admin123";
                hash.addData(password.toUtf8());    //添加要加密的数据
                password = hash.result().toHex();   //添加加密结果

                QString sql_insert = QString("INSERT INTO ADMIN_INFO VALUES('%1','%2')")
                                         .arg(username).arg(password);

                if(query.exec(sql_insert))
                {
                    qDebug()<<"管理员密码已生成";
                }
            }
        }
        if(!query_create.exec(sql_create2))
        {
            qDebug()<<"员工信息表创建失败";
        }
        if(!query_create.exec(sql_create3))
        {
            qDebug()<<"考勤表创建失败";
        }
        if(query_create.exec(sql_create4))
        {
            QString sql_select = QString("SELECT * FROM TIME_SET");
            QSqlQuery query;
            if(query.exec(sql_select) && !query.next())
            {
                QString sql_insert = QString("INSERT INTO TIME_SET VALUES(%1,'%2','%3',%4)")
                                         .arg(1).arg("08:30:00").arg("17:30:00").arg(30);
                if(query.exec(sql_insert))
                {
                    qDebug()<<"考勤时间已初始化";
                }
            }
        }
    }
    else
    {
        QMessageBox::warning(this,"提示","数据库打开失败",QMessageBox::Ok);
    }

}

MainWindow::~MainWindow()
{
    sql.close();
    delete ui;
}

void MainWindow::setControlsEnabled(bool enabled)
{
    ui->action_serversetting->setEnabled(enabled);
}

void MainWindow::setControlsEnabled2(bool enabled)
{

    ui->action_count->setEnabled(enabled);
    ui->action_manager->setEnabled(enabled);
    ui->action_timesetting->setEnabled(enabled);
    ui->action_usersetting->setEnabled(enabled);
    ui->action_emhelp->setEnabled(enabled);
}
/*为6个action选择对应的界面*/
//登录
void MainWindow::on_action_login_triggered()
{
    if(ui->action_login->text() == "登录")
    {
        Login *login = new Login(this);
        login->exec();
        setControlsEnabled(login->isLoginSuccess());
        ui->action_login->setText("退出登录");
    }
    else
    {
        QMessageBox box;
        box.setWindowTitle("提示");
        box.setText("是否确定退出");
        box.setIcon(QMessageBox::Information);
        box.setStandardButtons(QMessageBox::Yes|QMessageBox::No);
        if(QMessageBox::Yes==box.exec()){
            setControlsEnabled(false);
            ui->action_login->setText("登录");
        }
        else
        {
            box.hide();
        }
    }
}

//服务器设置
void MainWindow::on_action_serversetting_triggered()
{
    if(ui->action_serversetting->text() == "服务器设置")
    {
        Settings *se = new Settings(this);
        QObject::connect(se,&Settings::comfirm,this,[this](const QHostAddress &ip,const quint16 &port){
            mServer = new QTcpServer(this);
            QObject::connect(mServer,&QTcpServer::newConnection,this,[this](){
                mSocket = mServer->nextPendingConnection();
                mSocket->peerAddress().toString();  //通过套接字获取连接成功的客户端ip
                mSocket->peerPort();                //通过套接字获取连接成功的客户端端口

                QObject::connect(mSocket,&QTcpSocket::readyRead,this,[this](){
                    //使用一个缓冲区，只有在缓冲区中至少存在 4 字节长度字段，并且存在完整消息体时，才解析 JSON。
                    m_recvBuf.append(mSocket->readAll());
                    while(true)
                    {
                        int newlinePos = m_recvBuf.indexOf('\n');
                        if(newlinePos == -1)
                        {
                            break;  //没收到完整的'\n'，等待下次readyRead
                        }
                        //取出完整的一条json数据，并从缓冲区移除
                        QByteArray rawJson = m_recvBuf.left(newlinePos).trimmed();
                        m_recvBuf.remove(0,newlinePos+1);

                        if(rawJson.isEmpty())
                        {
                            continue;
                        }

                        //解析json
                        QJsonParseError parseError;
                        QJsonDocument doc = QJsonDocument::fromJson(rawJson,&parseError);
                        if(parseError.error != QJsonParseError::NoError || !doc.isObject())
                        {
                            qDebug()<<"JSON解析失败" << parseError.errorString();
                            continue;
                        }

                        QJsonObject obj = doc.object();
                        QString name = obj.value("name").toString();
                        QString department = obj.value("department").toString();
                        QString protype = obj.value("protype").toString();
                        QString problem = obj.value("problem").toString();

                        //ui->listWidget->addItem(name+" "+department+" "+protype+" "+problem);

                        auto item_time = new QStandardItem(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
                        auto item_name = new QStandardItem(name);
                        auto item_department = new QStandardItem(department);
                        auto item_protype = new QStandardItem(protype);
                        auto item_problem = new QStandardItem(problem);

                        model->setItem(row,0,item_time);
                        model->setItem(row,1,item_name);
                        model->setItem(row,2,item_department);
                        model->setItem(row,3,item_protype);
                        model->setItem(row,4,item_problem);
                        row++;
                    }
                });
            });
            mServer->listen(QHostAddress::AnyIPv4,port);
        });
        se->exec();

        setControlsEnabled2(se->isSetted());
        ui->action_serversetting->setText("取消设置");
    }
    else
    {
        QMessageBox box;
        box.setWindowTitle("提示");
        box.setText("是否确定取消设置");
        box.setIcon(QMessageBox::Information);
        box.setStandardButtons(QMessageBox::Yes|QMessageBox::No);
        if(QMessageBox::Yes==box.exec()){
            setControlsEnabled2(false);
            ui->action_serversetting->setText("服务器设置");
        }
        else
        {
            box.hide();
        }
    }
}

//用户设置
void MainWindow::on_action_usersetting_triggered()
{
    ui->stackedWidget->setCurrentIndex(4);
}

//员工管理
void MainWindow::on_action_manager_triggered()
{
    ui->stackedWidget->setCurrentIndex(1);
    on_pushButton_refresh_clicked();
}

//报表统计
void MainWindow::on_action_count_triggered()
{
    ui->stackedWidget->setCurrentIndex(2);
}

//考勤时间设置
void MainWindow::on_action_timesetting_triggered()
{
    ui->stackedWidget->setCurrentIndex(3);
}

void MainWindow::on_action_emhelp_triggered()
{
    ui->stackedWidget->setCurrentIndex(5);
}

//添加管理员，将stackedWidget设置成第一个页面
void MainWindow::on_pushButton_addadmin_clicked()
{
    ui->stackedWidget_2->setCurrentIndex(1);
}

//删除管理员
void MainWindow::on_pushButton_deleteadmin_clicked()
{
    ui->stackedWidget_2->setCurrentIndex(2);
}

//添加管理员信息到数据库
void MainWindow::on_pushButton_ensure_clicked()
{
    QCryptographicHash hash(QCryptographicHash::Md5);
    QString password = ui->lineEdit_passwd->text();
    hash.addData(password.toUtf8());
    password = hash.result().toHex();

    QString str = QString("INSERT INTO ADMIN_INFO VALUES('%1','%2')").arg(ui->lineEdit_username->text()).arg(password);
    QSqlQuery query;
    if(!query.exec(str))
    {
        QMessageBox::warning(this,"提示","添加失败，已存在该管理员信息，请重新输入",QMessageBox::Ok);
        ui->lineEdit_username->clear();
        ui->lineEdit_passwd->clear();
    }
    else
    {
        QMessageBox::information(this,"提示","添加成功",QMessageBox::Ok);
    }
}

void MainWindow::on_pushButton_refresh_clicked()
{
    QString str = QString("SELECT * FROM STAFF_INFO ORDER BY userid ASC");
    QSqlQuery query;
    if(!query.exec(str))
    {
        QMessageBox::warning(this,"提示","查询失败");
        return ;
    }
    if(query.next())
    {
        ui->tableWidget_eminfo->setRowCount(0);
        int row = ui->tableWidget_eminfo->rowCount();
        ui->tableWidget_eminfo->insertRow(row);    //插入行
        ui->tableWidget_eminfo->setItem(row,0,new QTableWidgetItem(query.value(0).toString()));    //在插入行的第0列插入数据
        ui->tableWidget_eminfo->setItem(row,1,new QTableWidgetItem(query.value(1).toString()));
        ui->tableWidget_eminfo->setItem(row,2,new QTableWidgetItem(query.value(2).toString()));
        ui->tableWidget_eminfo->setItem(row,3,new QTableWidgetItem(query.value(3).toString()));
        ui->tableWidget_eminfo->setItem(row,4,new QTableWidgetItem(query.value(4).toString()));
        ui->tableWidget_eminfo->setItem(row,5,new QTableWidgetItem(query.value(5).toString()));
        ui->tableWidget_eminfo->setItem(row,6,new QTableWidgetItem(query.value(6).toString()));
        ui->tableWidget_eminfo->setItem(row,7,new QTableWidgetItem(query.value(7).toString()));
        ui->label_count->setText(QString("总计：%1 名员工").arg(ui->tableWidget_eminfo->rowCount()));
    }

}

//保存设置工作时间
void MainWindow::on_pushButton_save_clicked()
{
    QString str = QString("UPDATE TIME_SET SET work_start = '%1', work_end = '%2',interval = %3 where id = %4")
                      .arg(ui->timeEdit_start->time().toString("HH:mm:ss"))
                        .arg(ui->timeEdit_end->time().toString("HH:mm:ss"))
                        .arg(ui->spinBox_interval->value())
                      .arg(1);
    QSqlQuery query;
    if(!query.exec(str))
    {
        QMessageBox::warning(this,"提示","保存失败",QMessageBox::Ok);
        return ;
    }
}


void MainWindow::on_pushButton_default_clicked()
{


}

