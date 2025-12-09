#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDateTime>
#include <QMessageBox>
#include <QRandomGenerator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    socket = new QTcpSocket(this);
    timer = new QTimer(this);
    isConnected = false;
    isTransmitting = false;

    ui->btnStart->setEnabled(false);
    ui->btnStop->setEnabled(false);

    connect(socket, SIGNAL(connected()), this, SLOT(onConnected()));
    connect(socket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
    connect(timer, SIGNAL(timeout()), this, SLOT(sendData()));

    ui->spinMin->setValue(0);
    ui->spinMax->setValue(100);
    ui->spinInterval->setValue(1000);
}

MainWindow::~MainWindow()
{
    if(socket->state() == QAbstractSocket::ConnectedState){
        socket->close();
    }
    delete socket;
    delete timer;
    delete ui;
}

void MainWindow::on_btnConnect_clicked()
{
    if(!isConnected){
        QString ip = ui->lineIP->text();

        if(ip.isEmpty()){
            QMessageBox::warning(this, "Erro", "Digite o IP do servidor");
            return;
        }

        ui->textLog->append("Tentando conectar a " + ip + ":1234...");
        ui->btnConnect->setEnabled(false);

        socket->connectToHost(ip, 1234);

        if(socket->waitForConnected(3000)){
            qDebug() << "Connected";
        } else {
            qDebug() << "Connection failed";
            ui->textLog->append("Falha na conexão!");
            ui->btnConnect->setEnabled(true);
        }
    } else {
        socket->disconnectFromHost();
        ui->textLog->append("Desconectando...");
    }
}

void MainWindow::on_btnStart_clicked()
{
    if(!isTransmitting){
        double min = ui->spinMin->value();
        double max = ui->spinMax->value();

        if(min >= max){
            QMessageBox::warning(this, "Erro", "Valor mínimo deve ser menor que o máximo");
            return;
        }

        int interval = ui->spinInterval->value();
        timer->start(interval);
        isTransmitting = true;

        ui->btnStart->setEnabled(false);
        ui->btnStop->setEnabled(true);
        ui->spinMin->setEnabled(false);
        ui->spinMax->setEnabled(false);
        ui->spinInterval->setEnabled(false);

        ui->textLog->append("=== Transmissão iniciada ===");
    }
}

void MainWindow::on_btnStop_clicked()
{
    if(isTransmitting){
        timer->stop();
        isTransmitting = false;

        ui->btnStart->setEnabled(true);
        ui->btnStop->setEnabled(false);
        ui->spinMin->setEnabled(true);
        ui->spinMax->setEnabled(true);
        ui->spinInterval->setEnabled(true);

        ui->textLog->append("=== Transmissão parada ===");
    }
}

void MainWindow::sendData()
{
    QDateTime datetime;
    QString str;
    qint64 msecdate;

    if(socket->state() == QAbstractSocket::ConnectedState){

        double min = ui->spinMin->value();
        double max = ui->spinMax->value();
        double random = QRandomGenerator::global()->bounded(1.0);
        double value = min + random * (max - min);

        msecdate = QDateTime::currentDateTime().toMSecsSinceEpoch();
        str = "set " + QString::number(msecdate) + " " +
              QString::number(value, 'f', 2) + "\r\n";

        qDebug() << str;
        qint64 bytesWritten = socket->write(str.toStdString().c_str());
        qDebug() << bytesWritten << " bytes written";

        if(socket->waitForBytesWritten(3000)){
            qDebug() << "wrote";

            QTime currentTime = QDateTime::fromMSecsSinceEpoch(msecdate).time();
            QString log = QString("%1 - Valor: %2")
                              .arg(currentTime.toString("HH:mm:ss"))
                              .arg(value, 0, 'f', 2);
            ui->textLog->append(log);
        } else {
            ui->textLog->append("Erro ao enviar dados!");
            on_btnStop_clicked();
        }
    } else {
        ui->textLog->append("Conexão perdida!");
        on_btnStop_clicked();
    }
}

void MainWindow::onConnected()
{
    isConnected = true;
    ui->btnConnect->setText("Desconectar");
    ui->btnConnect->setEnabled(true);
    ui->btnStart->setEnabled(true);
    ui->lineIP->setEnabled(false);
    ui->textLog->append(">>> Conectado com sucesso! <<<");
}

void MainWindow::onDisconnected()
{
    isConnected = false;
    ui->btnConnect->setText("Conectar");
    ui->btnConnect->setEnabled(true);
    ui->btnStart->setEnabled(false);
    ui->btnStop->setEnabled(false);
    ui->lineIP->setEnabled(true);

    if(isTransmitting){
        timer->stop();
        isTransmitting = false;
        ui->spinMin->setEnabled(true);
        ui->spinMax->setEnabled(true);
        ui->spinInterval->setEnabled(true);
    }

    ui->textLog->append(">>> Desconectado <<<");
}
