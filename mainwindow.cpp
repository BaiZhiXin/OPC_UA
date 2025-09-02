#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QMessageBox>
#include <QCloseEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // OPC服务器地址
    QString str = ui->lineEdit_3->text();

    cli.connectToOPCServer(str);

    nodeIds.clear();

    if(str == "opc.tcp://59.67.224.89:53530/OPCUA/SimulationServer"){
        UA_NodeId rootNode = UA_NODEID_NUMERIC(3, 1013);
        cli.browseNodeRecursive(nodeIds, 3, {UA_NODECLASS_UNSPECIFIED}, rootNode);
        UA_NodeId_clear(&rootNode);
    }else{
        cli.browseNodeRecursive(nodeIds, 3);
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_pushButton_2_clicked()
{
    cli.disconnectFromServer();
}


void MainWindow::on_pushButton_3_clicked()
{
    // OPC服务器地址
    QString str = ui->lineEdit_3->text();

    cli.connectToOPCServer(str);

    nodeIds.clear();

    if(str == "opc.tcp://59.67.224.89:53530/OPCUA/SimulationServer"){
        // UA_NodeId rootNode = UA_NODEID_NUMERIC(3, 1013);
        cli.browseNodeRecursive(nodeIds, 3, {UA_NODECLASS_UNSPECIFIED});//, rootNode);
        // UA_NodeId_clear(&rootNode);
    }else{
        cli.browseNodeRecursive(nodeIds, 3);
    }
}

// 写入
void MainWindow::on_pushButton_4_clicked()
{
    OPC::NodeIdType nodeIdType = OPC::NodeIdType(ui->comboBox->currentIndex());


    switch(ui->comboBox_2->currentIndex()){
    case 0:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::FLOAT, ui->lineEdit_Write->text().toFloat());
    }break;
    case 1:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::BOOLEAN, ui->lineEdit_Write->text().toInt());
    }break;
    case 2:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::INT32, ui->lineEdit_Write->text().toLong());
    }break;
    case 3:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::UINT32, ui->lineEdit_Write->text().toULong());
    }break;
    case 4:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::STRING, ui->lineEdit_Write->text());
    }break;
    case 5:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::BYTESTRING, QByteArray::fromHex(ui->lineEdit_Write->text().toUtf8()));
    }break;
    case 6:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::DATETIME, ui->dateTimeEdit->dateTime());
    }break;
    case 7:{
        cli.writeValue(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::GUID, OPC::stringToGuid(ui->lineEdit_Write->text()));
    }break;
    }
}

// 同步读取

void MainWindow::on_pushButton_clicked()
{
    OPC::NodeIdType nodeIdType = OPC::NodeIdType(ui->comboBox->currentIndex());
    QString disStr;

    switch(ui->comboBox_2->currentIndex()){
    case 0:{
        float value = cli.readValue<float>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::FLOAT);
        disStr = QString::number(value);
    }break;
    case 1:{
        bool value = cli.readValue<bool>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::BOOLEAN);
        disStr = QString::number(value);
    }break;
    case 2:{
        qint32 value = cli.readValue<qint32>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::INT32);
        disStr = QString::number(value);
    }break;
    case 3:{
        quint32 value = cli.readValue<quint32>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::UINT32);
        disStr = QString::number(value);
    }break;
    case 4:{
        QString value = cli.readValue<QString>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::STRING);
        disStr = value;
    }       break;
    case 5:{
        QByteArray value = cli.readValue<QByteArray>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::BYTESTRING);
        disStr = value.toHex();
    }break;
    case 6:{
        QDateTime value = cli.readValue<QDateTime>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::DATETIME);
        disStr = value.toString();
    }break;
    case 7:{
        QUuid value = cli.readValue<QUuid>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, OPC::GUID);
        disStr = value.toString();
    }break;
    }

    ui->textBrowser->append(disStr);
    ui->textBrowser->moveCursor(QTextCursor::End);
}

// 异步读取
void MainWindow::on_pushButton_5_clicked()
{
    OPC::NodeIdType nodeIdType = OPC::NodeIdType(ui->comboBox->currentIndex());


    switch(ui->comboBox_2->currentIndex()){
    case 0:{
        cli.readValueAsync<float>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](float value, bool success){
                Q_UNUSED(success);
                addToTextBrowser(value);
            }, OPC::FLOAT);
    }break;
    case 1:{
        cli.readValueAsync<bool>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](bool value, bool success){
                Q_UNUSED(success);
                addToTextBrowser(value);
            }, OPC::BOOLEAN);
    }break;
    case 2:{
        cli.readValueAsync<qint32>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](qint32 value, bool success){
                Q_UNUSED(success);
                addToTextBrowser(value);
            }, OPC::INT32);
    }break;
    case 3:{
        cli.readValueAsync<quint32>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](quint32 value, bool success){
                Q_UNUSED(success);
                addToTextBrowser(value);
            }, OPC::UINT32);
    }break;
    case 4:{
        cli.readValueAsync<QString>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QString value, bool success){
                Q_UNUSED(success);
                addToTextBrowser(value);
            }, OPC::STRING);
    }break;
    case 5:{
        cli.readValueAsync<QByteArray>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QByteArray value, bool success){
                Q_UNUSED(success);
                Q_UNUSED(value);
                ui->textBrowser->append(value.toHex());
                // addToTextBrowser(value);
            }, OPC::BYTESTRING);
    }break;
    case 6:{
        cli.readValueAsync<QDateTime>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QDateTime value, bool success){
                Q_UNUSED(success);
                addToTextBrowser(value);
            }, OPC::DATETIME);
    }break;
    case 7:{
        cli.readValueAsync<QUuid>(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QUuid value, bool success){
                Q_UNUSED(success);
                addToTextBrowser(value);
            }, OPC::GUID);
    }break;
    }

}

// 订阅节点
void MainWindow::on_pushButton_6_clicked()
{
    OPC::NodeIdType nodeIdType = OPC::NodeIdType(ui->comboBox->currentIndex());


    switch(ui->comboBox_2->currentIndex()){
    case 0:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toFloat());
        });
    }break;
    case 1:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toBool());
        });
    }break;
    case 2:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toInt());
        });
    }break;
    case 3:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toUInt());
        });
    }break;
    case 4:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toString());
        });
    }break;
    case 5:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toByteArray());
        });
    }break;
    case 6:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toDateTime());
        });
    }break;
    case 7:{
        cli.subscribeToNodeInfo(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType, [=](QVariant value){
            addToTextBrowser(value.toUuid());
        });
    }break;
    }
}

// 取消订阅
void MainWindow::on_pushButton_7_clicked()
{
    OPC::NodeIdType nodeIdType = OPC::NodeIdType(ui->comboBox->currentIndex());


    switch(ui->comboBox_2->currentIndex()){
    case 0:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    case 1:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    case 2:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    case 3:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    case 4:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    case 5:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    case 6:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    case 7:{
        cli.deleteMonitor(ui->lineEdit->text().toUInt(), ui->lineEdit_2->text(), nodeIdType);
    }break;
    }

}



void MainWindow::on_pushButton_8_clicked()
{
    for(auto& node:nodeIds){
        cli.subscribeToNodeId(node, [=](QVariant value){
            QString str = value.toString();
            addToTextBrowser(str);
        });
    }
}


void MainWindow::on_pushButton_9_clicked()
{
    for(auto& node:nodeIds){
        cli.deleteMonitorByNodeId(node);
    }
}


void MainWindow::on_pushButton_10_clicked()
{
    ui->textBrowser->clear();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if(QMessageBox::question(this, "关闭确认", "是否确认关闭?") == QMessageBox::Yes){
        event->accept();

    }else{
        event->ignore();

    }
}

