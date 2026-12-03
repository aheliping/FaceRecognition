#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"

#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QMediaDevices>
#include <QSqlQuery>
#include <QSqlError>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    timer = new QTimer(this);

    QLabel *label = new QLabel(this);
    label->setText(QString("%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")));
    ui->statusbar->addWidget(label);
    timer->setInterval(1000);
    QObject::connect(timer,&QTimer::timeout,this,[label](){
        label->setText(QString("%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")));
    });
    timer->start();

    model = new QStandardItemModel(0,7,this);   //设置0行6列
    model->setHorizontalHeaderLabels({"姓名","工号","日期","上班时间","下班时间","上班状态","下班状态"});
    ui->tableView_info->setModel(model);
    ui->tableView_info->verticalHeader()->setVisible(false);    //隐藏左侧行数

    sp = new QTextToSpeech(this);
    //初始化人脸识别引擎
    static ModelSetting FD_model("C:/SeetaFace/bin/model/fd_2_00.dat",SEETA_DEVICE_AUTO);
    static ModelSetting PD_model("C:/SeetaFace/bin/model/pd_2_00_pts5.dat",SEETA_DEVICE_AUTO);
    static ModelSetting FR_model("C:/SeetaFace/bin/model/fr_2_10.dat",SEETA_DEVICE_AUTO);
    engine = new FaceEngine(FD_model, PD_model, FR_model);
    engine->Load("C:/hlp_code/8.QT-pro/FaceRecognition/faces.db");
    camera_list = QMediaDevices::videoInputs();//获取所有的摄像头信息

    cap = new QImageCapture(this);  //创建截屏对象
    session = new QMediaCaptureSession(this);   //会话捕捉对象
    session->setImageCapture(cap);

    //截屏信号
    QObject::connect(cap,&QImageCapture::imageCaptured,this,[this](int id, const QImage &preview){
        QPixmap map = map.fromImage(preview);
        map = map.scaled(ui->label_pic->size());
        ui->label_pic->setPixmap(map);
        //使用QImage构造Mat对象
        cv::Mat srcData(preview.height(), preview.width(),
                        CV_8UC4,const_cast<uchar *>(preview.constBits()),
                        static_cast<size_t>(preview.bytesPerLine()));

        //将四通道图像转为三通道
        cv::cvtColor(srcData, srcData, cv::COLOR_BGRA2BGR);

        //seetaface的识别处理的数据处理：图像原始数据(Mat)，像素宽度、高度和位数，位数必须是3
        seetaData.data = srcData.data;
        seetaData.width = srcData.cols;
        seetaData.height = srcData.rows;
        seetaData.channels = srcData.channels();
        if(mode == RegisterMode)    //注册人脸
        {
            face_id = engine->Register(seetaData);
            if(face_id < 0)
            {
                QMessageBox::warning(this,"提示","未检测到人脸，请正对摄像头重新采集",QMessageBox::Ok);
                sp->say("未检测到人脸，请正对摄像头重新采集");
                return ;
            }

            imagePath = QString("C:/faces/%1.jpg").arg(face_id);
            preview.save(imagePath, "JPG");
        }
        else if(mode == ClockInMode)    //考勤识别
        {
            int64_t index = -1;
            float similarity = 0.0f;
            QString name;
            QString id;
            QString department;
            QString start_status,end_status;    //上班打卡状态，下班打卡状态
            QTime worktime,endtime;
            QDateTime now = QDateTime::currentDateTime();
            QString today = QDate::currentDate().toString("yyyy-MM-dd");
            QString imgpath;
            int interval = 0;
            size_t ret = engine->QueryTop(seetaData,1,&index,&similarity);
            if (ret == 0 || ret == static_cast<size_t>(-1))
            {
                QMessageBox::warning(this, "提示", "未识别到已注册人员",QMessageBox::Ok);
                return;
            }

            if (similarity < 0.7f)  // 相似度过低则识别失败
            {
                QMessageBox::warning(this, "提示", "相似度过低，识别失败",QMessageBox::Ok);
                return;
            }
            //识别到人脸，在数据库中找人脸信息
            QString str = QString("SELECT username,userid,department,image FROM STAFF_INFO WHERE face_id = %1").arg(index);
            QSqlQuery query_staff,query_time;
            if(!query_staff.exec(str))
            {
                QMessageBox::warning(this,"提示","查询失败",QMessageBox::Ok);
                return;
            }
            if(query_staff.next())
            {
                name = query_staff.value(0).toString();
                id = query_staff.value(1).toString();   //员工id
                department = query_staff.value(2).toString();
                imgpath = query_staff.value(3).toString();
            }
            else
            {
                QMessageBox::warning(this,"提示","未查询到信息",QMessageBox::Ok);
                return ;
            }

            QString sql_str = QString("SELECT work_start,work_end,interval FROM TIME_SET WHERE id = 1");
            if(!query_time.exec(sql_str))
            {
                QMessageBox::warning(this, "提示", "查询失败",QMessageBox::Ok);
                return;
            }
            if (!query_time.next())    //获取数据库中的上班时间、下班时间和打卡间隔
            {
                QMessageBox::warning(this, "提示", "没有找到考勤时间设置", QMessageBox::Ok);
                return;
            }

            worktime = query_time.value(0).toTime();  //上班时间
            endtime = query_time.value(1).toTime();   //下班时间
            interval = query_time.value(2).toInt();   //打卡间隔

            QSqlQuery query_re(database);
            query_re.prepare("SELECT start_time, end_time, start_status, end_status "
                             "FROM TIME_SHEET WHERE userid = ? AND work_date = ?");
            query_re.addBindValue(id);
            query_re.addBindValue(today);

            if (!query_re.exec())
            {
                qDebug() << "查询考勤记录失败:" << query_re.lastError().text();
                QMessageBox::warning(this, "提示", "查询考勤记录失败", QMessageBox::Ok);
                return;
            }

            QTime nowTime = now.time();
            QString statusText;

            if (!query_re.next())
            {
                // 今天还没有记录，这是上班打卡
                if (nowTime <= worktime)
                {
                    start_status = "正常";
                }
                else
                {
                    start_status = "迟到";
                }

                QSqlQuery query_in(database);
                query_in.prepare(
                    "INSERT INTO TIME_SHEET("
                    "username,userid,department,work_date,start_time,start_status,similar"
                    ") VALUES(?,?,?,?,?,?,?)"
                    );

                query_in.addBindValue(name);
                query_in.addBindValue(id);
                query_in.addBindValue(department);
                query_in.addBindValue(today);
                query_in.addBindValue(nowTime.toString("HH:mm:ss"));
                query_in.addBindValue(start_status);
                query_in.addBindValue(similarity);

                if (!query_in.exec())
                {
                    QString err = query_in.lastError().text();
                    qDebug() << "上班打卡失败:" << err;
                    if (err.contains("UNIQUE", Qt::CaseInsensitive))
                    {
                        QMessageBox::warning(this, "提示", "请勿重复打卡", QMessageBox::Ok);
                    }
                    else
                    {
                        QMessageBox::warning(this, "提示", "打卡失败，请重试", QMessageBox::Ok);
                    }
                    return;
                }

                statusText = start_status;
            }
            else
            {
                // 今天已经有记录
                QString startTime = query_re.value(0).toString();
                QString endTime   = query_re.value(1).toString();
                QString storedEndStatus = query_re.value(3).toString();

                if (!endTime.isEmpty())
                {
                    // 上下班都已经打过
                    statusText = storedEndStatus.isEmpty() ? "已完成" : storedEndStatus;
                    QMessageBox::information(this, "提示", "今日打卡已完成", QMessageBox::Ok);
                }
                else
                {
                    // 已经上班打卡，还没有下班，这是下班打卡
                    QDateTime lastPunch(
                        QDate::fromString(today, "yyyy-MM-dd"),
                        QTime::fromString(startTime, "HH:mm:ss")
                        );

                    qint64 diffSeconds = lastPunch.secsTo(now);
                    if (diffSeconds >= 0 && diffSeconds < interval)
                    {
                        QString t = QString("请不要重复打卡，%1s后再试").arg(interval);
                        QMessageBox::warning(this, "提示", t, QMessageBox::Ok);
                        sp->say(t);
                        return;
                    }

                    if (nowTime >= endtime)
                    {
                        end_status = "正常";
                    }
                    else
                    {
                        end_status = "早退";
                    }

                    QSqlQuery query_up(database);
                    query_up.prepare(
                        "UPDATE TIME_SHEET "
                        "SET end_time = ?, end_status = ?, similar = ? "
                        "WHERE userid = ? AND work_date = ?"
                        );

                    query_up.addBindValue(nowTime.toString("HH:mm:ss"));
                    query_up.addBindValue(end_status);
                    query_up.addBindValue(similarity);
                    query_up.addBindValue(id);
                    query_up.addBindValue(today);

                    if (!query_up.exec())
                    {
                        qDebug() << "下班打卡失败:" << query_up.lastError().text();
                        QMessageBox::warning(this, "提示", "打卡失败，请重试", QMessageBox::Ok);
                        return;
                    }

                    statusText = end_status;
                }
            }

            QPixmap pix(imagePath);
            pix = pix.scaled(ui->label_pix->size());
            ui->label_pix->setPixmap(pix);
            ui->label_name->setText(name);
            ui->label_SN->setText(id);
            ui->label_department->setText(department);
            ui->label_similar->setText(QString::number(similarity * 100, 'f', 2) + "%");
            ui->progressBar_similar->setValue(static_cast<int>(similarity * 100));
            ui->label_time->setText(QDateTime::currentDateTime().toString("HH:mm:ss"));
            ui->label_status->setText(statusText);
            ui->groupBox_3->setVisible(true);
        }
        else
        {
            QString id;
            int64_t index = -1;
            float similarity = 0.0f;
            size_t ret = engine->QueryTop(seetaData,1,&index,&similarity);
            if (ret == 0 || ret == static_cast<size_t>(-1))
            {
                QMessageBox::warning(this, "提示", "未识别到已注册人员",QMessageBox::Ok);
                return;
            }

            if (similarity < 0.7f)  // 相似度过低则识别失败
            {
                QMessageBox::warning(this, "提示", "相似度过低，识别失败",QMessageBox::Ok);
                return;
            }
            //识别到人脸，在数据库中找人脸信息
            QString str = QString("SELECT userid FROM STAFF_INFO WHERE face_id = %1").arg(index);
            QSqlQuery query_staff;
            if(!query_staff.exec(str))
            {
                QMessageBox::warning(this,"提示","查询失败",QMessageBox::Ok);
                return;
            }
            if(query_staff.next())
            {

                id = query_staff.value(0).toString();   //员工id
            }
            else
            {
                QMessageBox::warning(this,"提示","未查询到信息",QMessageBox::Ok);
                return ;
            }
            QString str2 = QString("SELECT username,userid,work_date,start_time,end_time,start_status,end_status WHERE userid = '%1'").arg(id);
            QSqlQuery query_str2;
            if(!query_str2.exec(str2))
            {
                QMessageBox::warning(this,"提示","查询失败",QMessageBox::Ok);
                return ;
            }
            ui->tableView_info->setVisible(true);
            if(query_str2.next())
            {
                int row = 0;
                model->removeRows(row,model->rowCount());
                model->setItem(row,0,new QStandardItem(query_str2.value(0).toString()));
                model->setItem(row,1,new QStandardItem(query_str2.value(1).toString()));
                model->setItem(row,2,new QStandardItem(query_str2.value(2).toString()));
                model->setItem(row,3,new QStandardItem(query_str2.value(3).toString()));
                model->setItem(row,4,new QStandardItem(query_str2.value(4).toString()));
                model->setItem(row,5,new QStandardItem(query_str2.value(5).toString()));
                model->setItem(row,6,new QStandardItem(query_str2.value(6).toString()));

                row++;
            }
        }
    });

    ui->groupBox->setVisible(false);
    ui->groupBox_2->setVisible(false);
    ui->groupBox_3->setVisible(false);
    ui->stackedWidget->setCurrentIndex(0);

    //当部门变化时，更新职位
    QObject::connect(ui->comboBox_department,&QComboBox::currentIndexChanged,this,[&](){
        switch(ui->comboBox_department->currentIndex())
        {
        case 1:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"人事经理","招聘专员","人事助理"});
            break;
        case 2:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"测试主管","软件测试工程师","测试助理","硬件测试工程师"});
            break;
        case 3:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"采购主管","采购专员","供应商管理专员"});
            break;
        case 4:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"研发经理","C/C++开发工程师","嵌入式开发工程师","Linux开发工程师"});
            break;
        case 5:
            ui->comboBox_position->clear();
            ui->comboBox_position->addItems({"计划主管","生产计划员","PMC专员"});
            break;
        default:
            ui->comboBox_position->clear();
            break;
        }
    });

    //数据库驱动
    database = QSqlDatabase::addDatabase("QSQLITE");
    //设置数据库路径名
    database.setDatabaseName("C:/hlp_code/8.QT-pro/FaceRecognition/AdminServer/build/Desktop_Qt_6_8_3_MinGW_64_bit_Debug/admin.dat");
    if(!database.open())
    {
        qDebug()<<"数据库打开失败";
    }

}

MainWindow::~MainWindow()
{
    database.close();
    delete ui;
}

//action:注册信息
void MainWindow::on_action_registerinfo_triggered()
{
    ui->stackedWidget->setCurrentIndex(1);
}

//考勤打卡
void MainWindow::on_action_cclockin_triggered()
{
    ui->stackedWidget->setCurrentIndex(2);
    ui->label_date->setText(QString("       日期：%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd")));

    QString str = QString("SELECT * FROM TIME_SET WHERE id = 1");
    QSqlQuery query;
    if(query.exec(str))
    {
        if(query.next())
        {
            ui->label_start_time->setText(QString("上班时间："+query.value(1).toString()));
            ui->label_endtime->setText(QString("下班时间："+query.value(2).toString()));
            ui->label_intervaltime->setText(QString("打卡间隔："+query.value(3).toString()+"s"));
        }
    }
    else
    {
        qDebug()<<query.lastError().text();
    }
}

//action:连接服务器
void MainWindow::on_action_connectto_triggered()
{
    if(ui->action_connectto->text() == "连接服务器")
    {
        mSocket = new QTcpSocket(this);
        //触发连接成功信号
        QObject::connect(mSocket,&QTcpSocket::connected,this,[this](){
            QMessageBox::information(this,"提示","成功连接服务器",QMessageBox::Ok);
            ui->action_connectto->setText("取消连接");
            return ;
        });

        //若服务器端口，则触发该信号
        connect(mSocket, &QTcpSocket::disconnected, this, [this]() {
            QMessageBox::warning(this,"提示","连接已断开",QMessageBox::Ok);
            ui->action_connectto->setText("连接服务器");
            return ;
        });

        // 建立连接，获取由对话框发送来的ip和端口数据
        connection *conn = new connection(this);
        QObject::connect(conn, &connection::comfirm, this, [this](const QHostAddress &ip, quint16 port) {
            serip = ip;
            serport = port;
            mSocket->connectToHost(serip, serport); //如果连接成功就会触发connected信号
        });
        //运行弹窗
        conn->exec();

        conn->deleteLater();
    }
    else    //服务器已连接的状态下断开连接服务器
    {
        if(mSocket)
        {
            mSocket->disconnectFromHost();
            ui->action_connectto->setText("连接服务器");
        }
    }
}

//action查看考勤
void MainWindow::on_action_view_triggered()
{
    ui->stackedWidget->setCurrentIndex(3);
    if (!view_widget)
    {
        view_widget = new QVideoWidget(ui->widget_capture_3);
        view_widget->resize(ui->widget_capture_3->size());
        view_widget->show();
    }

    if (!ca)
    {
        ca = new QCamera(camera_list[1], this);
    }

    session->setCamera(ca);
    session->setVideoOutput(view_widget);
    ca->start();
}

//action：联系管理员
void MainWindow::on_action_contact_triggered()
{
    ui->stackedWidget->setCurrentIndex(4);
}

//反馈按钮的槽函数
void MainWindow::on_pushButton_feedback_clicked()
{
    QString name = ui->lineEdit_fname->text();
    QString department = ui->comboBox_depart->currentText();
    QString protype = ui->comboBox_type->currentText();
    QString problem = ui->textEdit->toPlainText();

    if(name.isEmpty())
    {
        QMessageBox::warning(this, "提示", "姓名不能为空", QMessageBox::Ok);
        return;
    }
    if(department.isEmpty())
    {
        QMessageBox::warning(this, "提示", "部门不能为空", QMessageBox::Ok);
        return;
    }
    if(protype.isEmpty())
    {
        QMessageBox::warning(this, "提示", "问题类型未选择", QMessageBox::Ok);
        return;
    }
    if(problem.isEmpty())
    {
        QMessageBox::warning(this, "提示", "问题描述不能为空", QMessageBox::Ok);
        return;
    }

    //构造json对象
    QJsonObject obj;
    obj.insert("name",name);
    obj.insert("department",department);
    obj.insert("protype",protype);
    obj.insert("problem",problem);

    //把json数据标准化存储
    QJsonDocument doc(obj);
    QByteArray data = doc.toJson(QJsonDocument::Compact) + "\n";

    //发送数据
    if(!mSocket || mSocket->state() != QAbstractSocket::ConnectedState)
    {
        QMessageBox::warning(this,"提示","服务器未连接",QMessageBox::Ok);
        return ;
    }
    mSocket->write(data);
    ui->lineEdit_fname->clear();
    ui->comboBox_depart->clear();
    ui->comboBox_type->clear();
    ui->textEdit->clear();
}

//打开摄像头
void MainWindow::on_pushButton_opencamera_clicked()
{
    ca = new QCamera(camera_list[1],this);  //指定摄像头
    camera_widget = new QVideoWidget(ui->widget_emcapture);//窗口对象
    camera_widget->resize(ui->widget_emcapture->size());    //设置窗口大小
    camera_widget->show();  //显示窗口
    session->setCamera(ca);
    session->setVideoOutput(camera_widget);

    ca->start();
    ui->pushButton_opencamera->setEnabled(false);
    ui->pushButton_closecamera->setEnabled(true);
    ui->pushButton_capture->setEnabled(true);
}

//关闭摄像头
void MainWindow::on_pushButton_closecamera_clicked()
{
    ca->stop();
    camera_widget->hide();
    ui->pushButton_opencamera->setEnabled(true);
    ui->pushButton_closecamera->setEnabled(false);
    ui->pushButton_capture->setEnabled(false);
    delete ca;
    delete camera_widget;
}

//采集人脸
void MainWindow::on_pushButton_capture_clicked()
{
    mode = RegisterMode;
    cap->capture();

    ui->label_capture->setText("√ 人脸信息已采集，请填写员工信息"); //3s后清空
    ui->pushButton_capture->setEnabled(false);
    ui->groupBox_2->setVisible(true);
    m_TimerId = startTimer(3000);
}

void MainWindow::timerEvent(QTimerEvent *event)
{
    ui->label_capture->clear();
}
//注册员工
void MainWindow::on_pushButton_register_clicked()
{
    ui->pushButton_capture->setEnabled(true);
    QString sexy;
    if(ui->radioButton_man->isChecked())
    {
        sexy = "男";
    }
    if(ui->radioButton_woman->isChecked())
    {
        sexy = "女";
    }

    QString str = QString("INSERT INTO STAFF_INFO VALUES(%1,'%2','%3','%4','%5','%6','%7','%8','%9')")
                      .arg(face_id).arg(ui->lineEdit_SN->text())
                        .arg(ui->lineEdit_name->text()).arg(sexy)
                        .arg(ui->comboBox_department->currentText())
                        .arg(ui->comboBox_position->currentText())
                        .arg(ui->lineEdit_phone->text())
                      .arg("在职").arg(imagePath);

    QSqlQuery query;
    if(!query.exec(str))
    {
        QMessageBox::warning(this,"提示","注册失败",QMessageBox::Ok);
        return ;
    }
    /*注册成功*/
    QString te = QString("注册成功,姓名：%1，工号：%2").arg(ui->lineEdit_name->text()).arg(ui->lineEdit_SN->text());
    engine->Save("C:/hlp_code/8.QT-pro/FaceRecognition/faces.db");
    ui->label_success->setText(te);
    sp->say(te);
    ui->stackedWidget->setCurrentIndex(0);

    ui->label_success->clear();
    on_pushButton_clearform_clicked();
}

//清空表单
void MainWindow::on_pushButton_clearform_clicked()
{
    ui->label_pic->clear();
    ui->lineEdit_name->clear();
    ui->lineEdit_SN->clear();

    ui->radioButton_man->setAutoExclusive(false);
    ui->radioButton_woman->setAutoExclusive(false);

    ui->radioButton_man->setChecked(false);
    ui->radioButton_woman->setChecked(false);

    ui->radioButton_man->setAutoExclusive(true);
    ui->radioButton_woman->setAutoExclusive(true);

    ui->comboBox_department->setCurrentIndex(0);
    ui->comboBox_position->clear();
    ui->lineEdit_phone->clear();
    ui->pushButton_capture->setEnabled(true);
}

//识别打卡
void MainWindow::on_pushButton_clockin_clicked()
{
    mode = ClockInMode;
    cap->capture();
}

//开始考勤
void MainWindow::on_pushButton_startclock_clicked()
{
    ca = new QCamera(camera_list[1],this);  //指定摄像头
    camera_widget = new QVideoWidget(ui->widget_capture_2);//窗口对象
    camera_widget->resize(ui->widget_capture_2->size());    //设置窗口大小
    camera_widget->show();  //显示窗口
    session->setCamera(ca);
    session->setVideoOutput(camera_widget);

    ca->start();
}

//停止考勤
void MainWindow::on_pushButton_stopclock_clicked()
{
    ca->stop();
    camera_widget->hide();
    delete ca;
    delete camera_widget;
}


void MainWindow::on_pushButton_recognition_clicked()
{
    mode = RecogMode;
    cap->capture();
}

