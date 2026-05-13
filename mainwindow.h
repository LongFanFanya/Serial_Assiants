#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QByteArray>
#include <QMainWindow>
#include <QSerialPort>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;
class QTimer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void refreshPorts();
    void toggleSerialPort();
    void readSerialData();
    void sendData();
    void updateAutoSend(bool enabled);
    void onSerialError(QSerialPort::SerialPortError error);

private:
    void buildUi();
    void updateControls(bool opened);
    void appendLog(const QString &direction, const QByteArray &data);
    QByteArray parseHexInput(const QString &text, bool *ok) const;
    QString bytesToHex(const QByteArray &data) const;
    QString timestamp() const;

    QSerialPort m_serial;
    QTimer *m_autoSendTimer = nullptr;

    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;
    QComboBox *m_flowControlCombo = nullptr;

    QPushButton *m_refreshButton = nullptr;
    QPushButton *m_openButton = nullptr;
    QPushButton *m_sendButton = nullptr;
    QPushButton *m_clearReceiveButton = nullptr;
    QPushButton *m_clearSendButton = nullptr;

    QTextEdit *m_receiveEdit = nullptr;
    QTextEdit *m_sendEdit = nullptr;
    QLineEdit *m_autoSendIntervalEdit = nullptr;
    QLabel *m_statusLabel = nullptr;

    QCheckBox *m_hexReceiveCheck = nullptr;
    QCheckBox *m_hexSendCheck = nullptr;
    QCheckBox *m_timestampCheck = nullptr;
    QCheckBox *m_appendNewlineCheck = nullptr;
    QCheckBox *m_autoSendCheck = nullptr;
};

#endif // MAINWINDOW_H
