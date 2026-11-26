#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QByteArray>
#include <QTcpSocket>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    socket= new QTcpSocket(this);
    timersolicitudes = new QTimer(this);

    connect(socket,&QTcpSocket::connected,this,[this](){ui->estado->setText("Conectado");});
    connect(socket, &QTcpSocket::disconnected, this, [this]() { ui->estado->setText("Desconectado"); });
    connect(socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) { ui->estado->setText(socket->errorString()); });
    connect(ui->btn_conectar,&QPushButton::clicked,this,&MainWindow::conectar_servidor);


    ui->intervalo->clear();
    ui->intervalo->addItem("Manual request",0);
    ui->intervalo->addItem("0,1 seg",100);
    ui->intervalo->addItem("0,5 seg",500);
    ui->intervalo->addItem("1 seg",1000);
    ui->intervalo->addItem("2 seg",2000);

    connect(ui->intervalo,&QComboBox::currentIndexChanged,this,&MainWindow::cambiar_intervalo);

    connect(ui->btn_request, &QPushButton::clicked,this, &MainWindow::enviar_trama);
    connect(ui->btn_limpiar_graficas, &QPushButton::clicked,
            this, &MainWindow::limpiar_graficas);
    connect(timersolicitudes, &QTimer::timeout,this, &MainWindow::enviar_trama);

    connect(socket, &QTcpSocket::readyRead,this, &MainWindow::recibir_datos);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::conectar_servidor()
{
    QString ip=ui->lineaip->text();
    int puerto = ui->puerto->value();
    socket->connectToHost(ip,puerto);
}

void MainWindow::enviar_trama()
{
    if (socket->state() != QAbstractSocket::ConnectedState)
    {
        qDebug() << "El servidor no esta conectado";
        return;
    }

    quint16 slave = ui->slave->value();
    quint16 direccion = ui->startdata->value();
    quint16 cantidad = ui->count->value();


    QByteArray trama;

    trama.append(char(slave));
    trama.append(char(0x03));

    trama.append(char(direccion >> 8));
    trama.append(char(direccion & 0xFF));

    trama.append(char(cantidad >> 8));
    trama.append(char(cantidad & 0xFF));


    uint16_t crc = CRC(reinterpret_cast<uint8_t*>(trama.data()),trama.size());

    trama.append(char(crc & 0xFF));
    trama.append(char(crc >> 8));


    socket->write(trama);

    qDebug() << "Trama enviada:" << trama.toHex(' ').toUpper();
}
uint16_t MainWindow::CRC(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < len; i++)
    {
        crc ^= data[i];

        for (int j = 0; j < 8; j++)
        {
        if (crc & 1)
         crc = (crc >> 1) ^ 0xA001;
        else
         crc >>= 1;
        }
    }

    return crc;
}
void MainWindow::cambiar_intervalo(int indice)
{
    int tiempo = ui->intervalo->itemData(indice).toInt();

    if (tiempo == 0)
        timersolicitudes->stop();
    else
        timersolicitudes->start(tiempo);
}


void MainWindow::recibir_datos()
{
    QByteArray trama = socket->readAll();

    if (trama.size() < 5 || quint8(trama.at(1)) != 0x03)
         return;

    int cantidadBytes = quint8(trama.at(2));

    if (trama.size() != cantidadBytes + 5)
        return;

    uint16_t crc = CRC(reinterpret_cast<uint8_t*>(trama.data()), trama.size() - 2);
    quint8 crcBajo = quint8(trama.at(trama.size() - 2));
    quint8 crcAlto = quint8(trama.at(trama.size() - 1));

    if (crcBajo != (crc & 0xFF) || crcAlto != (crc >> 8))
        return;

    registrosRecibidos.clear();

    for (int i = 0; i < cantidadBytes; i += 2)
    {
        quint8 alto = quint8(trama.at(3 + i));
        quint8 bajo = quint8(trama.at(4 + i));
        quint16 valor = (quint16(alto) << 8) | bajo;

        registrosRecibidos.append(valor);
    }

    graficar_datos();
}

void MainWindow::graficar_datos()
{
    if (registrosRecibidos.isEmpty())
        return;

    const double muestraActual = numeroMuestra++;

    for (int i = 0; i < registrosRecibidos.size(); ++i)
    {

        if (ui->grafico->graphCount() <= i)
        {
            QCPGraph *curva = ui->grafico->addGraph();
            curva->setPen(QPen(Qt::black));

        }

        ui->grafico->graph(i)->addData(muestraActual, registrosRecibidos.at(i));
    }



    ui->grafico->rescaleAxes();
    ui->grafico->replot();
}

void MainWindow::limpiar_graficas()
{
    ui->grafico->clearGraphs();
    numeroMuestra = 0;
    ui->grafico->replot();
}
