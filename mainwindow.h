#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QTimer>
#include <stdint.h>
#include <QVector>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
private slots:
    void conectar_servidor();
    void enviar_trama();
    void cambiar_intervalo(int indice);
    void recibir_datos();
    void graficar_datos();
    void limpiar_graficas();

private:
    Ui::MainWindow *ui;

    QTcpSocket *socket;
    QTimer *timersolicitudes;
    uint16_t CRC(uint8_t *data, uint16_t len);
    QVector<quint16> registrosRecibidos;
    quint64 numeroMuestra = 0;
};
#endif // MAINWINDOW_H
