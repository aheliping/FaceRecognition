#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "settings.h"
#include "login.h"
#include "delinfo.h"
#include "editinfo.h"
#include "editpro.h"

#include <QMessageBox>
#include <QSqlQuery>
#include <QCryptographicHash>
#include <QDebug>
#include <QSqlError>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTime>
#include <QFile>
#include <QFileDialog>
#include <QTextStream>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    QFile file(":/styles/style.qss");
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(file.readAll());
        qApp->setStyleSheet(styleSheet);
        file.close();
    }

    QLabel *label = new QLabel(this);
    label->setText(QString("%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")));
    ui->statusbar->addWidget(label);
    timer = new QTimer(this);
    timer->setInterval(1000);
    QObject::connect(timer,&QTimer::timeout,this,[label](){
        label->setText(QString("%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")));
    });
    timer->start();

    ui->stackedWidget->setCurrentIndex(0);
    ui->stackedWidget_2->setCurrentIndex(0);

    //员工反馈表
    model = new QStandardItemModel(0,8,this);    //设置0行8列
    model->setHorizontalHeaderLabels({"编号","时间","工号","姓名","部门","问题类型","问题描述","处理状态"});    //设置表头标签
    ui->tableView->setModel(model);    //为tableview设置model
    ui->tableView->verticalHeader()->setVisible(false);    //隐藏左侧行数
    QHeaderView *header = ui->tableView->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Stretch);
    header->setDefaultAlignment(Qt::AlignLeft);

    //员工考勤表
    model_clock = new QStandardItemModel(0,8,this);
    model_clock->setHorizontalHeaderLabels({"姓名","工号","部门","日期","上班时间","下班时间","上班状态","下班状态"});
    ui->tableView_recording->setModel(model_clock);
    ui->tableView_recording->verticalHeader()->setVisible(false);    //隐藏左侧行数
    QHeaderView *header1 = ui->tableView_recording->horizontalHeader();
    header1->setSectionResizeMode(QHeaderView::Stretch);
    header1->setDefaultAlignment(Qt::AlignLeft);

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
        //管理员表：账号，密码
        QString sql_create = QString("CREATE TABLE IF NOT EXISTS ADMIN_INFO(username text unique,password text)");

        //员工信息表：人脸id，员工工号，员工姓名，性别，部门，职位，电话，状态，图片
        QString sql_create2 = QString("CREATE TABLE IF NOT EXISTS STAFF_INFO(face_id int,userid text unique,username text,"
                                      "sex text,department text,position text,phone text,status text,image text)");

        //考勤表：姓名，工号，部门，日期，上班打卡时间，签退时间，状态，相似度
        QString sql_create3 = QString("CREATE TABLE IF NOT EXISTS TIME_SHEET(username text,userid text,department text,"
                                      "work_date text,start_time text,end_time text,"
                                      "start_status text,end_status text,similar real,UNIQUE(userid, work_date))");

        //工作时间表：id，上班时间，下班时间，打卡间隔
        QString sql_create4 = QString("CREATE TABLE IF NOT EXISTS TIME_SET(id int,work_start time,work_end time,interval int)");

        //员工反馈表：编号，时间，员工id，姓名，部门，问题类型，问题描述，处理状态（默认值：未处理）
        QString sql_create5 = QString("CREATE TABLE IF NOT EXISTS QUESTION_SHEET(id INTEGER PRIMARY KEY AUTOINCREMENT,commit_time text,userid text,name text, "
                                      "department text,question_type text,ques_dec text,status text default '未处理')");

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
            qDebug() << "sql执行失败";
            qDebug() << "错误sql语句" << sql_create2;
            qDebug()<< "员工信息表创建失败,错误信息" << query_create.lastError().text();
        }
        if(!query_create.exec(sql_create3))
        {
            qDebug() << "sql执行失败";
            qDebug() << "错误sql语句" << sql_create3;
            qDebug()<<"考勤表创建失败,错误信息" << query_create.lastError().text();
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
        if(!query_create.exec(sql_create5))
        {
            qDebug() << "sql执行失败";
            qDebug() << "错误sql语句" << sql_create5;
            qDebug()<<"员工反馈表创建失败,错误信息" << query_create.lastError().text();
        }
    }
    else
    {
        qDebug()<<"数据库打开失败：" << sql.lastError().text();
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
//action：登录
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

//action：服务器设置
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
                        QString proid = obj.value("proid").toString();
                        QString time = obj.value("time").toString();
                        QString id = obj.value("id").toString();
                        QString name = obj.value("name").toString();
                        QString department = obj.value("department").toString();
                        QString protype = obj.value("protype").toString();
                        QString problem = obj.value("problem").toString();
                        QString status = obj.value("status").toString();

                        auto item_proid = new QStandardItem(proid);
                        auto item_time = new QStandardItem(time);
                        auto item_id = new QStandardItem(id);
                        auto item_name = new QStandardItem(name);
                        auto item_department = new QStandardItem(department);
                        auto item_protype = new QStandardItem(protype);
                        auto item_problem = new QStandardItem(problem);
                        auto item_status = new QStandardItem(status);

                        model->setItem(row,0,item_proid);
                        model->setItem(row,1,item_time);
                        model->setItem(row,2,item_id);
                        model->setItem(row,3,item_name);
                        model->setItem(row,4,item_department);
                        model->setItem(row,5,item_protype);
                        model->setItem(row,6,item_problem);
                        model->setItem(row,7,item_status);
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

//action：员工管理
void MainWindow::on_action_manager_triggered()
{
    ui->stackedWidget->setCurrentIndex(1);
    on_pushButton_refresh_clicked();
}

//编辑员工信息
void MainWindow::on_pushButton_editinfo_clicked()
{
    Editinfo *ei = new Editinfo(this);
    if(ei->exec() == QDialog::Accepted)
    {
        on_pushButton_refresh_clicked();
    }
}

//删除员工信息
void MainWindow::on_pushButton_deleteinfo_clicked()
{
    Delinfo *di = new Delinfo(this);
    if(di->exec() == QDialog::Accepted)
    {
        on_pushButton_refresh_clicked();
    }
}

//搜索员工信息
void MainWindow::on_pushButton_search_clicked()
{
    QString sql;
    QSqlQuery query;

    if(ui->checkBox_sn->isChecked() && !ui->checkBox_depart->isChecked())
    {
        sql = QString("SELECT * FROM STAFF_INFO WHERE userid = '%1'").arg(ui->lineEdit_sn->text());
    }
    else if(!ui->checkBox_sn->isChecked() && ui->checkBox_depart->isChecked())
    {
        sql = QString("SELECT * FROM STAFF_INFO WHERE department = '%1' AND status != '已离职' ").arg(ui->comboBox_depart->currentText());
    }
    else if(ui->checkBox_sn->isChecked() && ui->checkBox_depart->isChecked())
    {
        sql = QString("SELECT * FROM STAFF_INFO WHERE userid = '%1' AND department = '%2' AND status != '已离职' ")
        .arg(ui->lineEdit_sn->text()).arg(ui->comboBox_depart->currentText());
    }
    else
    {
        QMessageBox::warning(this,"提示","请选择搜索方式ID/部门",QMessageBox::Ok);
        return ;
    }
    if(!query.exec(sql))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << sql;
        qDebug()<<"员工反馈表创建失败,错误信息" << query.lastError().text();
        return ;
    }
    ui->tableWidget_eminfo->setRowCount(0);
    if(!query.next())
    {
        QMessageBox::warning(this,"提示","未查询到信息",QMessageBox::Ok);
        return ;
    }

    do
    {
        int row = ui->tableWidget_eminfo->rowCount();
        ui->tableWidget_eminfo->insertRow(row);    //插入行
        ui->tableWidget_eminfo->setItem(row,0,new QTableWidgetItem(query.value(1).toString()));    //在插入行的第0列插入数据
        ui->tableWidget_eminfo->setItem(row,1,new QTableWidgetItem(query.value(2).toString()));
        ui->tableWidget_eminfo->setItem(row,2,new QTableWidgetItem(query.value(3).toString()));
        ui->tableWidget_eminfo->setItem(row,3,new QTableWidgetItem(query.value(4).toString()));
        ui->tableWidget_eminfo->setItem(row,4,new QTableWidgetItem(query.value(5).toString()));
        ui->tableWidget_eminfo->setItem(row,5,new QTableWidgetItem(query.value(6).toString()));
        ui->tableWidget_eminfo->setItem(row,6,new QTableWidgetItem(query.value(7).toString()));
        ui->label_count->setText(QString("总计：%1 名员工").arg(ui->tableWidget_eminfo->rowCount()));
    }while(query.next());
}

//员工管理界面的刷新按钮
void MainWindow::on_pushButton_refresh_clicked()
{
    ui->tableWidget_eminfo->setRowCount(0);
    QString str = QString("SELECT * FROM STAFF_INFO WHERE status != '%1'").arg("已离职");
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<<"查询员工信息失败,错误信息" << query.lastError().text();
        return ;
    }
    if(!query.next())
    {
        QMessageBox::warning(this,"提示","未查询到员工信息",QMessageBox::Ok);
        return ;
    }
    do
    {
        int row = ui->tableWidget_eminfo->rowCount();
        ui->tableWidget_eminfo->insertRow(row);    //插入行
        ui->tableWidget_eminfo->setItem(row,0,new QTableWidgetItem(query.value(1).toString()));    //在插入行的第0列插入数据
        ui->tableWidget_eminfo->setItem(row,1,new QTableWidgetItem(query.value(2).toString()));
        ui->tableWidget_eminfo->setItem(row,2,new QTableWidgetItem(query.value(3).toString()));
        ui->tableWidget_eminfo->setItem(row,3,new QTableWidgetItem(query.value(4).toString()));
        ui->tableWidget_eminfo->setItem(row,4,new QTableWidgetItem(query.value(5).toString()));
        ui->tableWidget_eminfo->setItem(row,5,new QTableWidgetItem(query.value(6).toString()));
        ui->tableWidget_eminfo->setItem(row,6,new QTableWidgetItem(query.value(7).toString()));
        ui->label_count->setText(QString("总计：%1 名员工").arg(ui->tableWidget_eminfo->rowCount()));
    }while(query.next());
}

//员工管理界面：导出员工信息
void MainWindow::on_pushButton_exportinfo_clicked()
{
    //弹出文件保存对话框
    QString fileName = QFileDialog::getSaveFileName(this,"导出员工信息",QString("%1.csv").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss")),"CSV文件(*.CSV)");
    //取消保存
    if(fileName.isEmpty())
        return ;
    //创建文件
    QFile file(fileName);
    //打开文件
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this,"导出失败","无法创建文件",QMessageBox::Ok);
        return ;
    }
    //创建文本流
    QTextStream out(&file);

    //设置UTF-8编码
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif

    //添加UTF-8 BOM
    out << QChar(0xFEFF);

    //取出当前表格的模型
    QAbstractItemModel *tableModel = ui->tableWidget_eminfo->model();
    if(!tableModel)
    {
        file.close();
        QMessageBox::warning(this,"提示","表格没有数据",QMessageBox::Ok);
        return ;
    }

    //CSV字段转义
    auto csvField = [](QString value)
    {
        value.replace("\"","\"\"");
        return "\"" + value + "\"";
    };

    //写表头
    QStringList headers;
    for(int col = 0;col < tableModel->columnCount();++col)
    {
        headers << csvField(tableModel->headerData(col,Qt::Horizontal).toString());
    }
    out << headers.join(",")<<"\n";

    //写当前表格的每一行
    for(int row = 0;row < tableModel->rowCount();++row)
    {
        if(ui->tableWidget_eminfo->isRowHidden(row))
            continue;
        QStringList fields;
        for(int col = 0;col < tableModel->columnCount();++col)
        {
            QModelIndex index = tableModel->index(row,col);
            fields << csvField(tableModel->data(index,Qt::DisplayRole).toString());
        }
        out << fields.join(",") << "\n";
    }
    file.close();
    QMessageBox::information(this,"提示","导出成功",QMessageBox::Ok);
}

//action：报表统计
void MainWindow::on_action_count_triggered()
{
    ui->stackedWidget->setCurrentIndex(2);
    on_pushButton_recount_clicked();
}

//报表统计界面的刷新按钮
void MainWindow::on_pushButton_recount_clicked()
{
    int row = 0;
    model_clock->removeRows(row,model_clock->rowCount());
    QString str = QString("SELECT username,userid,department,work_date,start_time,end_time,start_status,end_status FROM TIME_SHEET");
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<<"查询员工考勤信息失败,错误信息" << query.lastError().text();
        return ;
    }
    if(!query.next())
    {
        QMessageBox::warning(this,"提示","未查询到考勤信息",QMessageBox::Ok);
        return ;
    }
    do
    {
        model_clock->setItem(row,0,new QStandardItem(query.value(0).toString()));
        model_clock->setItem(row,1,new QStandardItem(query.value(1).toString()));
        model_clock->setItem(row,2,new QStandardItem(query.value(2).toString()));
        model_clock->setItem(row,3,new QStandardItem(query.value(3).toString()));
        model_clock->setItem(row,4,new QStandardItem(query.value(4).toString()));
        model_clock->setItem(row,5,new QStandardItem(query.value(5).toString()));
        model_clock->setItem(row,6,new QStandardItem(query.value(6).toString()));
        model_clock->setItem(row,7,new QStandardItem(query.value(7).toString()));
        row++;
    }while(query.next());
}

//报表统计界面的导出按钮
void MainWindow::on_pushButton_export_clicked()
{
    //弹出文件保存对话框
    QString fileName = QFileDialog::getSaveFileName(this,"导出员工考勤",QString("%1.csv").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss")),"CSV文件(*.CSV)");
    //取消保存
    if(fileName.isEmpty())
        return ;
    //创建文件
    QFile file(fileName);
    //打开文件
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this,"导出失败","无法创建文件",QMessageBox::Ok);
        return ;
    }
    //创建文本流
    QTextStream out(&file);

    //设置UTF-8编码
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif

    //添加UTF-8 BOM
    out << QChar(0xFEFF);

    //取出当前表格的模型
    QAbstractItemModel *tableModel = ui->tableView_recording->model();
    if(!tableModel)
    {
        file.close();
        QMessageBox::warning(this,"提示","表格没有数据",QMessageBox::Ok);
        return ;
    }

    //CSV字段转义
    auto csvField = [](QString value)
    {
        value.replace("\"","\"\"");
        return "\"" + value + "\"";
    };

    //写表头
    QStringList headers;
    for(int col = 0;col < tableModel->columnCount();++col)
    {
        headers << csvField(tableModel->headerData(col,Qt::Horizontal).toString());
    }
    out << headers.join(",")<<"\n";

    //写当前表格的每一行
    for(int row = 0;row < tableModel->rowCount();++row)
    {
        if(ui->tableView_recording->isRowHidden(row))
            continue;
        QStringList fields;
        for(int col = 0;col < tableModel->columnCount();++col)
        {
            QModelIndex index = tableModel->index(row,col);
            fields << csvField(tableModel->data(index,Qt::DisplayRole).toString());
        }
        out << fields.join(",") << "\n";
    }
    file.close();
    QMessageBox::information(this,"提示","导出成功",QMessageBox::Ok);
}

//报表统计界面：查询员工考勤记录
void MainWindow::on_pushButton_checkout_clicked()
{
    QString str;
    if(ui->checkBox_cname->isChecked() && !ui->checkBox_cdate->isChecked() && !ui->checkBox_cdepartment->isChecked())
    {
        str = QString("SELECT * FROM TIME_SHEET WHERE username = '%1'")
                  .arg(ui->lineEdit_cname->text());
    }
    else if(!ui->checkBox_cname->isChecked() && ui->checkBox_cdate->isChecked() && !ui->checkBox_cdepartment->isChecked())
    {
        str = QString("SELECT * FROM TIME_SHEET WHERE work_date BETWEEN '%1' AND '%2'")
                  .arg(ui->dateEdit_cdate->date().toString("yyyy-MM-dd"))
                  .arg(ui->dateEdit_cdate_2->date().toString("yyyy-MM-dd"));
    }
    else if(!ui->checkBox_cname->isChecked() && !ui->checkBox_cdate->isChecked() && ui->checkBox_cdepartment->isChecked())
    {
        str = QString("SELECT * FROM TIME_SHEET WHERE department = '%1'")
                  .arg(ui->comboBox_cdepartment->currentText());
    }
    else if(ui->checkBox_cname->isChecked() && ui->checkBox_cdate->isChecked() && !ui->checkBox_cdepartment->isChecked())
    {
        str = QString("SELECT * FROM TIME_SHEET WHERE username = '%1' AND work_date BETWEEN '%2' AND '%3'")
                    .arg(ui->lineEdit_cname->text())
                    .arg(ui->dateEdit_cdate->date().toString("yyyy-MM-dd"))
                    .arg(ui->dateEdit_cdate_2->date().toString("yyyy-MM-dd"));
    }
    else if(ui->checkBox_cname->isChecked() && !ui->checkBox_cdate->isChecked() && ui->checkBox_cdepartment->isChecked())
    {
        str = QString("SELECT * FROM TIME_SHEET WHERE username = '%1' AND department = '%2'")
                    .arg(ui->lineEdit_cname->text())
                    .arg(ui->comboBox_cdepartment->currentText());
    }
    else if(!ui->checkBox_cname->isChecked() && ui->checkBox_cdate->isChecked() && ui->checkBox_cdepartment->isChecked())
    {
        str = QString("SELECT * FROM TIME_SHEET WHERE work_date BETWEEN '%1' AND '%2' AND department = '%3'")
                    .arg(ui->dateEdit_cdate->date().toString("yyyy-MM-dd"))
                    .arg(ui->dateEdit_cdate_2->date().toString("yyyy-MM-dd"))
                    .arg(ui->comboBox_cdepartment->currentText());
    }
    else if(ui->checkBox_cname->isChecked() && ui->checkBox_cdate->isChecked() && ui->checkBox_cdepartment->isChecked())
    {
        str = QString("SELECT * FROM TIME_SHEET WHERE username = '%1' AND work_date BETWEEN '%2' AND '%3' AND department = '%4'")
                        .arg(ui->lineEdit_cname->text())
                        .arg(ui->dateEdit_cdate->date().toString("yyyy-MM-dd"))
                        .arg(ui->dateEdit_cdate_2->date().toString("yyyy-MM-dd"))
                        .arg(ui->comboBox_cdepartment->currentText());
    }
    else
    {
        QMessageBox::warning(this,"提示","您还未选择查询方式",QMessageBox::Ok);
        return ;
    }
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug()<<"查询员工考勤信息失败,错误信息" << query.lastError().text();
        return ;
    }
    int row = 0;
    model_clock->removeRows(row,model_clock->rowCount());
    if(!query.next())
    {
        QMessageBox::warning(this,"提示","未查询到相关考勤信息",QMessageBox::Ok);
        return ;
    }
    do
    {
        model_clock->setItem(row,0,new QStandardItem(query.value(0).toString()));
        model_clock->setItem(row,1,new QStandardItem(query.value(1).toString()));
        model_clock->setItem(row,2,new QStandardItem(query.value(2).toString()));
        model_clock->setItem(row,3,new QStandardItem(query.value(3).toString()));
        model_clock->setItem(row,4,new QStandardItem(query.value(4).toString()));
        model_clock->setItem(row,5,new QStandardItem(query.value(5).toString()));
        model_clock->setItem(row,6,new QStandardItem(query.value(6).toString()));
        model_clock->setItem(row,7,new QStandardItem(query.value(7).toString()));
        row++;
    }while(query.next());
}

//action:考勤时间设置
void MainWindow::on_action_timesetting_triggered()
{
    ui->stackedWidget->setCurrentIndex(3);
    QString str = QString("SELECT work_start, work_end, interval FROM TIME_SET WHERE id = 1");
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug() << "考勤时间查询失败,错误信息" << query.lastError().text();
        return ;
    }
    if(query.next())
    {
        ui->timeEdit_start->setTime(query.value(0).toTime());
        ui->timeEdit_end->setTime(query.value(1).toTime());
        ui->spinBox_interval->setValue(query.value(2).toInt());
    }
}

//保存设置工作时间
void MainWindow::on_pushButton_save_clicked()
{
    if(ui->timeEdit_start->time() >= ui->timeEdit_end->time())
    {
        QMessageBox::warning(this,"提示","上班时间要早于下班时间",QMessageBox::Ok);
        return ;
    }
    QString str = QString("UPDATE TIME_SET SET work_start = '%1', work_end = '%2',interval = %3 WHERE id = %4")
    .arg(ui->timeEdit_start->time().toString("HH:mm:ss"))
        .arg(ui->timeEdit_end->time().toString("HH:mm:ss"))
        .arg(ui->spinBox_interval->value())
        .arg(1);
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug() << "保存工作时间失败,错误信息" << query.lastError().text();
        return ;
    }
    QMessageBox::warning(this,"提示","保存成功",QMessageBox::Ok);
    QString str2 = QString("SELECT work_start,work_end,interval FROM TIME_SET WHERE id = 1");
    if(query.exec(str2))
    {
        if(query.next())
        {
            ui->timeEdit_start->setTime(query.value(0).toTime());
            ui->timeEdit_end->setTime(query.value(1).toTime());
            ui->spinBox_interval->setValue(query.value(2).toInt());
        }
    }
    else
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str2;
        qDebug() << "保存工作时间失败,错误信息" << query.lastError().text();
    }
}

//恢复默认时间
void MainWindow::on_pushButton_default_clicked()
{
    QMessageBox::StandardButton reply = QMessageBox::question(this,"确认恢复","是否确认恢复默认?",QMessageBox::Yes | QMessageBox::No,QMessageBox::No);
    if(reply != QMessageBox::Yes)
    {
        return ;
    }
    QString str = QString("UPDATE TIME_SET SET work_start = '08:30:00',work_end = '17:30:00',interval = 30 WHERE id = 1");
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug() << "恢复默认工作时间失败,错误信息" << query.lastError().text();
        return ;
    }

    QString str2 = QString("SELECT work_start,work_end,interval FROM TIME_SET WHERE id = 1");
    QSqlQuery query2;
    if(!query2.exec(str2))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str2;
        qDebug() << "刷新时间失败,错误信息" << query2.lastError().text();
        return ;
    }
    if(query2.next())
    {
        ui->timeEdit_start->setTime(query2.value(0).toTime());
        ui->timeEdit_end->setTime(query2.value(1).toTime());
        ui->spinBox_interval->setValue(query2.value(2).toInt());
    }
    QMessageBox::information(this,"提示","恢复默认成功",QMessageBox::Ok);
}

//action：用户设置
void MainWindow::on_action_usersetting_triggered()
{
    ui->stackedWidget->setCurrentIndex(4);
}

//添加管理员，将stackedWidget设置成第一个页面
void MainWindow::on_pushButton_addadmin_clicked()
{
    ui->stackedWidget_2->setCurrentIndex(1);
}

//删除管理员
void MainWindow::on_pushButton_deleteadmin_clicked()
{
    ui->comboBox_admin->clear();
    ui->stackedWidget_2->setCurrentIndex(2);
    QString str = QString("SELECT username FROM ADMIN_INFO");
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug() << "删除管理员失败,错误信息" << query.lastError().text();
        return ;
    }
    if(!query.next())
    {
        QMessageBox::warning(this,"提示","未查询到管理员信息",QMessageBox::Ok);
        return ;
    }
    do
    {
        ui->comboBox_admin->addItem(query.value(0).toString());
    }while(query.next());
}

//添加管理员信息到数据库
void MainWindow::on_pushButton_ensure_clicked()
{
    QCryptographicHash hash(QCryptographicHash::Md5);
    QString password = ui->lineEdit_passwd->text();
    hash.addData(password.toUtf8());
    password = hash.result().toHex();

    QString str = QString("INSERT INTO ADMIN_INFO VALUES('%1','%2')")
                      .arg(ui->lineEdit_username->text()).arg(password);
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug() << "添加管理员失败,错误信息" << query.lastError().text();
        QMessageBox::warning(this,"提示","添加失败",QMessageBox::Ok);
        ui->lineEdit_username->clear();
        ui->lineEdit_passwd->clear();
    }
    else
    {
        QMessageBox::information(this,"提示","添加成功",QMessageBox::Ok);
    }
}

//删除管理员按钮
void MainWindow::on_pushButton_del_clicked()
{
    if(ui->comboBox_admin->currentText() == "admin")
    {
        QMessageBox::warning(this,"删除失败","admin用户不能删除",QMessageBox::Ok);
    }
    else
    {
        QMessageBox::StandardButton reply = QMessageBox::question(this,"确认删除",QString("确认删除管理员%1吗?").arg(ui->comboBox_admin->currentText()),
                                                                  QMessageBox::Yes | QMessageBox::No,QMessageBox::No);
        if(reply != QMessageBox::Yes)
        {
            return ;
        }
        QString str = QString("DELETE FROM ADMIN_INFO WHERE username = '%1'").arg(ui->comboBox_admin->currentText());
        QSqlQuery query;
        if(!query.exec(str))
        {
            qDebug() << "sql执行失败";
            qDebug() << "错误sql语句" << str;
            qDebug() << "删除管理员失败,错误信息" << query.lastError().text();
            QMessageBox::warning(this,"提示","删除失败",QMessageBox::Ok);
            return ;
        }
        QMessageBox::information(this,"提示","删除成功",QMessageBox::Ok);
        ui->comboBox_admin->clear();
        QString str_sl = QString("SELECT username FROM ADMIN_INFO");
        QSqlQuery query_sl;
        if(!query_sl.exec(str_sl))
        {
            qDebug() << "sql执行失败";
            qDebug() << "错误sql语句" << str;
            qDebug() << "查询管理员失败,错误信息" << query.lastError().text();
            return ;
        }
        if(!query.next())
        {
            QMessageBox::warning(this,"提示","未查询到管理员",QMessageBox::Ok);
            return ;
        }
        do
        {
            ui->comboBox_admin->addItem(query_sl.value(0).toString());
        }while(query_sl.next());
    }
}

//action:员工反馈
void MainWindow::on_action_emhelp_triggered()
{
    ui->stackedWidget->setCurrentIndex(5);
    on_pushButton_update_clicked();
}

//员工反馈界面的下拉框变化时处理
void MainWindow::on_comboBox_status_currentTextChanged(const QString &arg1)
{
    int row = 0;
    model->removeRows(row,model->rowCount());
    QString str = QString("SELECT * FROM QUESTION_SHEET WHERE status = '%1'").arg(arg1);
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug() << "查询反馈消息失败,错误信息" << query.lastError().text();
        return ;
    }
    if(!query.next())
    {
        QMessageBox::warning(this,"提示","未查询到反馈消息",QMessageBox::Ok);
        return ;
    }
    do
    {
        model->setItem(row,0,new QStandardItem(query.value(0).toString()));
        model->setItem(row,1,new QStandardItem(query.value(1).toString()));
        model->setItem(row,2,new QStandardItem(query.value(2).toString()));
        model->setItem(row,3,new QStandardItem(query.value(3).toString()));
        model->setItem(row,4,new QStandardItem(query.value(4).toString()));
        model->setItem(row,5,new QStandardItem(query.value(5).toString()));
        model->setItem(row,6,new QStandardItem(query.value(6).toString()));
        model->setItem(row,7,new QStandardItem(query.value(7).toString()));
        row++;
    }while(query.next());
}

//变更反馈处理状态
void MainWindow::on_pushButton_editstatus_clicked()
{
    Editpro *ep = new Editpro(this);
    if(ep->exec() == QDialog::Accepted)
    {
        on_pushButton_update_clicked();
    }
}

//员工反馈界面的刷新按钮
void MainWindow::on_pushButton_update_clicked()
{
    ui->comboBox_status->setCurrentIndex(0);
    int row = 0;
    model->removeRows(row,model->rowCount());
    QString str = QString("SELECT * FROM QUESTION_SHEET");
    QSqlQuery query;
    if(!query.exec(str))
    {
        qDebug() << "sql执行失败";
        qDebug() << "错误sql语句" << str;
        qDebug() << "刷新反馈消息失败,错误信息" << query.lastError().text();
        return ;
    }
    if(!query.next())
    {
        QMessageBox::warning(this,"提示","未查询到反馈信息",QMessageBox::Ok);
        return ;
    }
    do
    {
        model->setItem(row,0,new QStandardItem(query.value(0).toString()));
        model->setItem(row,1,new QStandardItem(query.value(1).toString()));
        model->setItem(row,2,new QStandardItem(query.value(2).toString()));
        model->setItem(row,3,new QStandardItem(query.value(3).toString()));
        model->setItem(row,4,new QStandardItem(query.value(4).toString()));
        model->setItem(row,5,new QStandardItem(query.value(5).toString()));
        model->setItem(row,6,new QStandardItem(query.value(6).toString()));
        model->setItem(row,7,new QStandardItem(query.value(7).toString()));
        row++;
    }while(query.next());
}


