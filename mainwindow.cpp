#include "mainwindow.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_autoSendTimer(new QTimer(this))
{
    buildUi();
    refreshPorts();
    updateControls(false);

    connect(&m_serial, &QSerialPort::readyRead, this, &MainWindow::readSerialData);
    connect(&m_serial, QOverload<QSerialPort::SerialPortError>::of(&QSerialPort::errorOccurred),
            this, &MainWindow::onSerialError);
    connect(m_autoSendTimer, &QTimer::timeout, this, &MainWindow::sendData);
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("MCU 串口调试助手"));
    resize(980, 680);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);

    auto *settingsGroup = new QGroupBox(QStringLiteral("串口设置"), central);
    auto *settingsLayout = new QGridLayout(settingsGroup);

    m_portCombo = new QComboBox(settingsGroup);
    m_baudCombo = new QComboBox(settingsGroup);
    m_dataBitsCombo = new QComboBox(settingsGroup);
    m_parityCombo = new QComboBox(settingsGroup);
    m_stopBitsCombo = new QComboBox(settingsGroup);
    m_flowControlCombo = new QComboBox(settingsGroup);
    m_refreshButton = new QPushButton(QStringLiteral("刷新"), settingsGroup);
    m_openButton = new QPushButton(QStringLiteral("打开串口"), settingsGroup);

    const QList<int> baudRates = {9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600};
    for (int baud : baudRates) {
        m_baudCombo->addItem(QString::number(baud), baud);
    }
    m_baudCombo->setCurrentText(QStringLiteral("115200"));

    m_dataBitsCombo->addItem(QStringLiteral("5"), QSerialPort::Data5);
    m_dataBitsCombo->addItem(QStringLiteral("6"), QSerialPort::Data6);
    m_dataBitsCombo->addItem(QStringLiteral("7"), QSerialPort::Data7);
    m_dataBitsCombo->addItem(QStringLiteral("8"), QSerialPort::Data8);
    m_dataBitsCombo->setCurrentText(QStringLiteral("8"));

    m_parityCombo->addItem(QStringLiteral("None"), QSerialPort::NoParity);
    m_parityCombo->addItem(QStringLiteral("Even"), QSerialPort::EvenParity);
    m_parityCombo->addItem(QStringLiteral("Odd"), QSerialPort::OddParity);
    m_parityCombo->addItem(QStringLiteral("Mark"), QSerialPort::MarkParity);
    m_parityCombo->addItem(QStringLiteral("Space"), QSerialPort::SpaceParity);

    m_stopBitsCombo->addItem(QStringLiteral("1"), QSerialPort::OneStop);
    m_stopBitsCombo->addItem(QStringLiteral("1.5"), QSerialPort::OneAndHalfStop);
    m_stopBitsCombo->addItem(QStringLiteral("2"), QSerialPort::TwoStop);

    m_flowControlCombo->addItem(QStringLiteral("None"), QSerialPort::NoFlowControl);
    m_flowControlCombo->addItem(QStringLiteral("RTS/CTS"), QSerialPort::HardwareControl);
    m_flowControlCombo->addItem(QStringLiteral("XON/XOFF"), QSerialPort::SoftwareControl);

    settingsLayout->addWidget(new QLabel(QStringLiteral("串口")), 0, 0);
    settingsLayout->addWidget(m_portCombo, 0, 1);
    settingsLayout->addWidget(m_refreshButton, 0, 2);
    settingsLayout->addWidget(new QLabel(QStringLiteral("波特率")), 0, 3);
    settingsLayout->addWidget(m_baudCombo, 0, 4);
    settingsLayout->addWidget(new QLabel(QStringLiteral("数据位")), 0, 5);
    settingsLayout->addWidget(m_dataBitsCombo, 0, 6);
    settingsLayout->addWidget(new QLabel(QStringLiteral("校验")), 1, 0);
    settingsLayout->addWidget(m_parityCombo, 1, 1);
    settingsLayout->addWidget(new QLabel(QStringLiteral("停止位")), 1, 3);
    settingsLayout->addWidget(m_stopBitsCombo, 1, 4);
    settingsLayout->addWidget(new QLabel(QStringLiteral("流控")), 1, 5);
    settingsLayout->addWidget(m_flowControlCombo, 1, 6);
    settingsLayout->addWidget(m_openButton, 0, 7, 2, 1);
    settingsLayout->setColumnStretch(8, 1);

    auto *receiveGroup = new QGroupBox(QStringLiteral("接收区"), central);
    auto *receiveLayout = new QVBoxLayout(receiveGroup);
    auto *receiveOptionLayout = new QHBoxLayout();
    m_hexReceiveCheck = new QCheckBox(QStringLiteral("HEX 显示"), receiveGroup);
    m_timestampCheck = new QCheckBox(QStringLiteral("显示时间戳"), receiveGroup);
    m_clearReceiveButton = new QPushButton(QStringLiteral("清空接收"), receiveGroup);
    receiveOptionLayout->addWidget(m_hexReceiveCheck);
    receiveOptionLayout->addWidget(m_timestampCheck);
    receiveOptionLayout->addStretch();
    receiveOptionLayout->addWidget(m_clearReceiveButton);
    m_receiveEdit = new QTextEdit(receiveGroup);
    m_receiveEdit->setReadOnly(true);
    receiveLayout->addLayout(receiveOptionLayout);
    receiveLayout->addWidget(m_receiveEdit);

    auto *sendGroup = new QGroupBox(QStringLiteral("发送区"), central);
    auto *sendLayout = new QVBoxLayout(sendGroup);
    auto *sendOptionLayout = new QHBoxLayout();
    m_hexSendCheck = new QCheckBox(QStringLiteral("HEX 发送"), sendGroup);
    m_appendNewlineCheck = new QCheckBox(QStringLiteral("追加 \\r\\n"), sendGroup);
    m_autoSendCheck = new QCheckBox(QStringLiteral("定时发送"), sendGroup);
    m_autoSendIntervalEdit = new QLineEdit(QStringLiteral("1000"), sendGroup);
    m_autoSendIntervalEdit->setFixedWidth(80);
    m_clearSendButton = new QPushButton(QStringLiteral("清空发送"), sendGroup);
    m_sendButton = new QPushButton(QStringLiteral("发送"), sendGroup);

    sendOptionLayout->addWidget(m_hexSendCheck);
    sendOptionLayout->addWidget(m_appendNewlineCheck);
    sendOptionLayout->addWidget(m_autoSendCheck);
    sendOptionLayout->addWidget(new QLabel(QStringLiteral("间隔 ms"), sendGroup));
    sendOptionLayout->addWidget(m_autoSendIntervalEdit);
    sendOptionLayout->addStretch();
    sendOptionLayout->addWidget(m_clearSendButton);
    sendOptionLayout->addWidget(m_sendButton);

    m_sendEdit = new QTextEdit(sendGroup);
    m_sendEdit->setPlaceholderText(QStringLiteral("输入要发送的数据。HEX 模式示例：01 03 00 00 00 02 C4 0B"));
    sendLayout->addLayout(sendOptionLayout);
    sendLayout->addWidget(m_sendEdit);

    m_statusLabel = new QLabel(QStringLiteral("未打开串口"), central);

    rootLayout->addWidget(settingsGroup);
    rootLayout->addWidget(receiveGroup, 1);
    rootLayout->addWidget(sendGroup);
    rootLayout->addWidget(m_statusLabel);
    setCentralWidget(central);

    connect(m_refreshButton, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_openButton, &QPushButton::clicked, this, &MainWindow::toggleSerialPort);
    connect(m_sendButton, &QPushButton::clicked, this, &MainWindow::sendData);
    connect(m_clearReceiveButton, &QPushButton::clicked, m_receiveEdit, &QTextEdit::clear);
    connect(m_clearSendButton, &QPushButton::clicked, m_sendEdit, &QTextEdit::clear);
    connect(m_autoSendCheck, &QCheckBox::toggled, this, &MainWindow::updateAutoSend);
}

void MainWindow::refreshPorts()
{
    const QString currentPort = m_portCombo->currentData().toString();
    m_portCombo->clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        QString label = info.portName();
        if (!info.description().isEmpty()) {
            label += QStringLiteral(" - ") + info.description();
        }
        m_portCombo->addItem(label, info.portName());
    }

    const int previousIndex = m_portCombo->findData(currentPort);
    if (previousIndex >= 0) {
        m_portCombo->setCurrentIndex(previousIndex);
    }

    m_statusLabel->setText(ports.isEmpty()
                               ? QStringLiteral("未发现串口设备")
                               : QStringLiteral("发现 %1 个串口").arg(ports.size()));
}

void MainWindow::toggleSerialPort()
{
    if (m_serial.isOpen()) {
        m_autoSendCheck->setChecked(false);
        m_serial.close();
        updateControls(false);
        m_statusLabel->setText(QStringLiteral("串口已关闭"));
        return;
    }

    if (m_portCombo->currentIndex() < 0) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("没有可打开的串口。"));
        return;
    }

    m_serial.setPortName(m_portCombo->currentData().toString());
    m_serial.setBaudRate(m_baudCombo->currentData().toInt());
    m_serial.setDataBits(static_cast<QSerialPort::DataBits>(m_dataBitsCombo->currentData().toInt()));
    m_serial.setParity(static_cast<QSerialPort::Parity>(m_parityCombo->currentData().toInt()));
    m_serial.setStopBits(static_cast<QSerialPort::StopBits>(m_stopBitsCombo->currentData().toInt()));
    m_serial.setFlowControl(static_cast<QSerialPort::FlowControl>(m_flowControlCombo->currentData().toInt()));

    if (!m_serial.open(QIODevice::ReadWrite)) {
        QMessageBox::critical(this, QStringLiteral("打开失败"), m_serial.errorString());
        return;
    }

    updateControls(true);
    m_statusLabel->setText(QStringLiteral("%1 已打开，%2 bps")
                               .arg(m_serial.portName())
                               .arg(m_serial.baudRate()));
}

void MainWindow::readSerialData()
{
    const QByteArray data = m_serial.readAll();
    if (!data.isEmpty()) {
        appendLog(QStringLiteral("RX"), data);
    }
}

void MainWindow::sendData()
{
    if (!m_serial.isOpen()) {
        m_autoSendCheck->setChecked(false);
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先打开串口。"));
        return;
    }

    QByteArray data;
    if (m_hexSendCheck->isChecked()) {
        bool ok = false;
        data = parseHexInput(m_sendEdit->toPlainText(), &ok);
        if (!ok) {
            m_autoSendCheck->setChecked(false);
            QMessageBox::warning(this, QStringLiteral("HEX 格式错误"),
                                 QStringLiteral("请输入偶数个十六进制字符，可用空格或换行分隔。"));
            return;
        }
    } else {
        data = m_sendEdit->toPlainText().toUtf8();
        if (m_appendNewlineCheck->isChecked()) {
            data.append("\r\n");
        }
    }

    if (data.isEmpty()) {
        return;
    }

    const qint64 written = m_serial.write(data);
    if (written < 0) {
        QMessageBox::critical(this, QStringLiteral("发送失败"), m_serial.errorString());
        return;
    }

    appendLog(QStringLiteral("TX"), data);
}

void MainWindow::updateAutoSend(bool enabled)
{
    if (!enabled) {
        m_autoSendTimer->stop();
        return;
    }

    bool ok = false;
    const int interval = m_autoSendIntervalEdit->text().toInt(&ok);
    if (!ok || interval <= 0) {
        m_autoSendCheck->setChecked(false);
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("定时发送间隔必须是大于 0 的毫秒数。"));
        return;
    }

    m_autoSendTimer->start(interval);
}

void MainWindow::onSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError || error == QSerialPort::TimeoutError) {
        return;
    }

    if (m_serial.isOpen()) {
        m_autoSendCheck->setChecked(false);
        m_serial.close();
        updateControls(false);
    }

    m_statusLabel->setText(QStringLiteral("串口错误：%1").arg(m_serial.errorString()));
}

void MainWindow::updateControls(bool opened)
{
    m_openButton->setText(opened ? QStringLiteral("关闭串口") : QStringLiteral("打开串口"));
    m_portCombo->setEnabled(!opened);
    m_baudCombo->setEnabled(!opened);
    m_dataBitsCombo->setEnabled(!opened);
    m_parityCombo->setEnabled(!opened);
    m_stopBitsCombo->setEnabled(!opened);
    m_flowControlCombo->setEnabled(!opened);
    m_refreshButton->setEnabled(!opened);
    m_sendButton->setEnabled(opened);
    m_autoSendCheck->setEnabled(opened);
}

void MainWindow::appendLog(const QString &direction, const QByteArray &data)
{
    QString line;
    if (m_timestampCheck->isChecked()) {
        line += timestamp() + QStringLiteral(" ");
    }

    line += QStringLiteral("[%1] ").arg(direction);
    if (direction == QStringLiteral("RX") && m_hexReceiveCheck->isChecked()) {
        line += bytesToHex(data);
    } else if (direction == QStringLiteral("TX") && m_hexSendCheck->isChecked()) {
        line += bytesToHex(data);
    } else {
        line += QString::fromUtf8(data);
    }

    m_receiveEdit->append(line);
}

QByteArray MainWindow::parseHexInput(const QString &text, bool *ok) const
{
    QString compact = text;
    compact.remove(QRegExp(QStringLiteral("\\s")));
    compact.remove(QStringLiteral("0x"), Qt::CaseInsensitive);

    if (compact.isEmpty() || compact.size() % 2 != 0) {
        *ok = false;
        return {};
    }

    QByteArray bytes;
    bytes.reserve(compact.size() / 2);
    for (int i = 0; i < compact.size(); i += 2) {
        bool byteOk = false;
        const char value = static_cast<char>(compact.mid(i, 2).toUInt(&byteOk, 16));
        if (!byteOk) {
            *ok = false;
            return {};
        }
        bytes.append(value);
    }

    *ok = true;
    return bytes;
}

QString MainWindow::bytesToHex(const QByteArray &data) const
{
    return QString::fromLatin1(data.toHex(' ').toUpper());
}

QString MainWindow::timestamp() const
{
    return QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
}
