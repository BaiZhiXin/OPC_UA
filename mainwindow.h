#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QThread>
#include "opcclass.h"
#include "ui_mainwindow.h"


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    template<typename T>
    void addToTextBrowser(T value){
        ui->textBrowser->append(QByteArray::number(value));
        ui->textBrowser->moveCursor(QTextCursor::End);
    }

signals:
    void connectToServer(QString url);
    void disconnectFromServer();

    void writeValueSignal(uint16_t nsIndex, QString identifier,OPCUACli::NodeIdType nodeType, OPCUACli::DataType dataType, QVariant& value);
    void readValueAsyncSignal(uint16_t nsIndex,QString& identifier, OPCUACli::NodeIdType nodeType, OPCUACli::DataType dataType, quint32 requestId=0);

private slots:

    void on_pushButton_clicked();

    void on_pushButton_2_clicked();

    void on_pushButton_3_clicked();

    void on_pushButton_4_clicked();

    void on_pushButton_5_clicked();

    void on_pushButton_6_clicked();

    void on_pushButton_7_clicked();


    void on_pushButton_8_clicked();

    void on_pushButton_9_clicked();

    void on_pushButton_10_clicked();

private:
    Ui::MainWindow *ui;
    OPCUACli cli;
    QVector<UA_NodeId> nodeIds;

    // QWidget interface
protected:
    void closeEvent(QCloseEvent *event);
};

template<>
inline void MainWindow::addToTextBrowser(QString value){
        ui->textBrowser->append(value);
        ui->textBrowser->moveCursor(QTextCursor::End);
}
template<>
inline void MainWindow::addToTextBrowser(QByteArray value){
        ui->textBrowser->append(value);
        ui->textBrowser->moveCursor(QTextCursor::End);
}
template<>
inline void MainWindow::addToTextBrowser(QUuid value){
        ui->textBrowser->append(value.toByteArray());
        ui->textBrowser->moveCursor(QTextCursor::End);
}
template<>
inline void MainWindow::addToTextBrowser(QDateTime value){
        ui->textBrowser->append(value.toString());
        ui->textBrowser->moveCursor(QTextCursor::End);
}

#endif // MAINWINDOW_H
