// Copyright (c) 2014-2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#if defined(HAVE_CONFIG_H)
#include <config/digibyte-config.h>
#endif

#include <qt/sendcoinsentry.h>
#include <qt/forms/ui_sendcoinsentry.h>

#include <qt/addressbookpage.h>
#include <qt/addresstablemodel.h>
#include <qt/guiutil.h>
#include <qt/paymentlink.h>
#include <qt/optionsmodel.h>
#include <qt/platformstyle.h>
#include <qt/qrimagewidget.h>
#include <qt/walletmodel.h>

#include <QApplication>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

QWidget* PaymentLinks::CreateSenderMessage(QWidget* parent)
{
    auto* row = new QWidget(parent);
    row->setObjectName("senderMessageRow");
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* text = new QLineEdit(row);
    text->setObjectName("senderMessage");
    text->setMaxLength(256);
    text->setPlaceholderText(QApplication::translate("PaymentLinks", "Message to share manually (not sent with payment)"));
    text->setToolTip(QApplication::translate("PaymentLinks", "Copy or show this text before sending. The wallet does not save it."));
    auto* copy = new QPushButton(QApplication::translate("PaymentLinks", "Copy message"), row);
    copy->setObjectName("copySenderMessage");
    auto* show = new QPushButton(QApplication::translate("PaymentLinks", "Show QR code"), row);
    show->setObjectName("showSenderQR");
#ifndef USE_QRCODE
    show->hide();
#endif
    layout->addWidget(text, 1);
    layout->addWidget(copy);
    layout->addWidget(show);
    for (auto* button : {copy, show}) {
        button->setAutoDefault(false);
        button->setEnabled(false);
        QObject::connect(text, &QLineEdit::textChanged, button, [button](const QString& value) {
            button->setEnabled(!value.trimmed().isEmpty() && !value.contains(QChar::Null));
        });
    }
    QObject::connect(copy, &QPushButton::clicked, row, [text] {
        QApplication::clipboard()->setText(text->text());
    });
    QObject::connect(show, &QPushButton::clicked, row, [row, text] {
        QDialog dialog(row);
        dialog.setWindowTitle(QApplication::translate("PaymentLinks", "Message only"));
        auto* layout = new QVBoxLayout(&dialog);
        auto* qr = new QRImageWidget(&dialog);
        qr->setQR(text->text(), {}, text->maxLength());
        layout->addWidget(qr, 0, Qt::AlignCenter);
        auto* close = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
        QObject::connect(close, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout->addWidget(close);
        dialog.exec();
    });
    return row;
}

void PaymentLinks::ClearSenderMessage(QWidget* row)
{
    row->findChild<QLineEdit*>("senderMessage")->clear();
}

SendCoinsEntry::SendCoinsEntry(const PlatformStyle *_platformStyle, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::SendCoinsEntry),
    platformStyle(_platformStyle)
{
    ui->setupUi(this);

    ui->addressBookButton->setIcon(platformStyle->SingleColorIcon(":/icons/address-book"));
    ui->pasteButton->setIcon(platformStyle->SingleColorIcon(":/icons/editpaste"));
    ui->deleteButton->setIcon(platformStyle->SingleColorIcon(":/icons/remove"));

    if (platformStyle->getUseExtraSpacing())
        ui->payToLayout->setSpacing(4);

    GUIUtil::setupAddressWidget(ui->payTo, this);
    new PaymentLinks::PasteFilter(ui->payTo, ui->pasteButton);
    ui->messageTextLabel->setTextFormat(Qt::PlainText);
    ui->messageTextLabel->setWordWrap(true);
    m_sender_message = PaymentLinks::CreateSenderMessage(this);
    ui->gridLayout->removeWidget(ui->line);
    ui->gridLayout->addWidget(m_sender_message, 4, 1);
    ui->gridLayout->addWidget(ui->line, 5, 0, 1, 2);

    // Connect signals
    connect(ui->payAmount, &DigiByteAmountField::valueChanged, this, &SendCoinsEntry::payAmountChanged);
    connect(ui->checkboxSubtractFeeFromAmount, &QCheckBox::toggled, this, &SendCoinsEntry::subtractFeeFromAmountChanged);
    connect(ui->deleteButton, &QPushButton::clicked, this, &SendCoinsEntry::deleteClicked);
    connect(ui->useAvailableBalanceButton, &QPushButton::clicked, this, &SendCoinsEntry::useAvailableBalanceClicked);
}

SendCoinsEntry::~SendCoinsEntry()
{
    delete ui;
}

void SendCoinsEntry::on_pasteButton_clicked()
{
    const QString text = QApplication::clipboard()->text().trimmed();
    if (text.contains(':')) {
        Q_EMIT paymentLinkPasted(text);
        return;
    }
    ui->payTo->setText(text);
}

void SendCoinsEntry::on_addressBookButton_clicked()
{
    if(!model)
        return;
    AddressBookPage dlg(platformStyle, AddressBookPage::ForSelection, AddressBookPage::SendingTab, this);
    dlg.setModel(model->getAddressTableModel());
    if(dlg.exec())
    {
        ui->payTo->setText(dlg.getReturnValue());
        ui->payAmount->setFocus();
    }
}

void SendCoinsEntry::on_payTo_textChanged(const QString &address)
{
    if (m_sender_message) {
        PaymentLinks::ClearSenderMessage(m_sender_message);
    }
    ui->messageTextLabel->clear();
    ui->messageTextLabel->hide();
    ui->messageLabel->hide();
    if (!recipient.address.isEmpty() && recipient.address != address) ui->addAsLabel->clear();
    updateLabel(address);
}

void SendCoinsEntry::setModel(WalletModel *_model)
{
    this->model = _model;

    if (_model && _model->getOptionsModel())
        connect(_model->getOptionsModel(), &OptionsModel::displayUnitChanged, this, &SendCoinsEntry::updateDisplayUnit);

    clear();
}

void SendCoinsEntry::clear()
{
    PaymentLinks::ClearSenderMessage(m_sender_message);
    recipient = SendCoinsRecipient{};
    // clear UI elements for normal payment
    ui->payTo->clear();
    ui->addAsLabel->clear();
    ui->payAmount->clear();
    if (model && model->getOptionsModel()) {
        ui->checkboxSubtractFeeFromAmount->setChecked(model->getOptionsModel()->getSubFeeFromAmount());
    }
    ui->messageTextLabel->clear();
    ui->messageTextLabel->hide();
    ui->messageLabel->hide();

    // update the display unit, to not use the default ("DGB")
    updateDisplayUnit();
}

void SendCoinsEntry::checkSubtractFeeFromAmount()
{
    ui->checkboxSubtractFeeFromAmount->setChecked(true);
}

void SendCoinsEntry::deleteClicked()
{
    Q_EMIT removeEntry(this);
}

void SendCoinsEntry::useAvailableBalanceClicked()
{
    Q_EMIT useAvailableBalance(this);
}

bool SendCoinsEntry::validate(interfaces::Node& node, QString& error)
{
    error.clear();
    if (!model) {
        error = tr("The wallet is not available.");
        return false;
    }

    if (!model->validateAddress(ui->payTo->text())) {
        ui->payTo->setValid(false);
        ui->payTo->setFocus();
        error = ui->payTo->text().trimmed().isEmpty()
            ? tr("Enter a DigiByte address in Pay To.")
            : tr("The Pay To field does not contain a valid DigiByte address.");
        return false;
    }

    if (!ui->payAmount->validate() || ui->payAmount->value(nullptr) <= 0) {
        ui->payAmount->setValid(false);
        ui->payAmount->setFocus();
        error = tr("Enter a valid amount greater than zero.");
        return false;
    }

    if (GUIUtil::isDust(node, ui->payTo->text(), ui->payAmount->value())) {
        ui->payAmount->setValid(false);
        ui->payAmount->setFocus();
        error = tr("The amount is too small to send. Enter a larger amount.");
        return false;
    }

    return true;
}

SendCoinsRecipient SendCoinsEntry::getValue()
{
    recipient.address = ui->payTo->text();
    recipient.label = ui->addAsLabel->text();
    recipient.amount = ui->payAmount->value();
    if (ui->messageTextLabel->text().isEmpty()) recipient.message.clear();
    recipient.fSubtractFeeFromAmount = (ui->checkboxSubtractFeeFromAmount->checkState() == Qt::Checked);

    return recipient;
}

QWidget *SendCoinsEntry::setupTabChain(QWidget *prev)
{
    QWidget::setTabOrder(prev, ui->payTo);
    QWidget::setTabOrder(ui->payTo, ui->addAsLabel);
    QWidget *w = ui->payAmount->setupTabChain(ui->addAsLabel);
    QWidget::setTabOrder(w, ui->checkboxSubtractFeeFromAmount);
    QWidget::setTabOrder(ui->checkboxSubtractFeeFromAmount, ui->addressBookButton);
    QWidget::setTabOrder(ui->addressBookButton, ui->pasteButton);
    QWidget::setTabOrder(ui->pasteButton, ui->deleteButton);
    return ui->deleteButton;
}

void SendCoinsEntry::setValue(const SendCoinsRecipient &value)
{
    PaymentLinks::ClearSenderMessage(m_sender_message);
    recipient = value;
    ui->payTo->setText(recipient.address);
    ui->addAsLabel->clear();
    QString details = recipient.message;
    if (!updateLabel(recipient.address)) {
        ui->addAsLabel->setText(recipient.label);
    } else if (!recipient.label.isEmpty() && recipient.label != ui->addAsLabel->text()) {
        details.prepend(tr("Payment link label: %1").arg(recipient.label) + (details.isEmpty() ? QString{} : QStringLiteral("\n")));
    }
    ui->messageTextLabel->setText(details);
    setPrivacy(m_privacy);
    if (value.amount) {
        ui->payAmount->setValue(value.amount);
        // A previous draft's fee setting must not reduce a requested amount.
        ui->checkboxSubtractFeeFromAmount->setChecked(value.fSubtractFeeFromAmount);
    } else {
        ui->payAmount->clear();
    }
}

void SendCoinsEntry::setAddress(const QString &address)
{
    ui->payTo->setText(address);
    ui->payAmount->setFocus();
}

void SendCoinsEntry::setAmount(const CAmount &amount)
{
    ui->payAmount->setValue(amount);
}

bool SendCoinsEntry::isClear()
{
    return ui->payTo->text().isEmpty() && ui->addAsLabel->text().isEmpty() &&
           ui->payAmount->value() == 0 && ui->messageTextLabel->text().isEmpty() &&
           m_sender_message->findChild<QLineEdit*>("senderMessage")->text().isEmpty();
}

void SendCoinsEntry::setCompactSenderMessage(bool compact)
{
    ui->gridLayout->setAlignment(m_sender_message, compact ? Qt::AlignLeft : Qt::Alignment{});
}

void SendCoinsEntry::setPrivacy(bool privacy)
{
    m_privacy = privacy;
    m_sender_message->setVisible(!privacy);
    const bool visible = !privacy && !ui->messageTextLabel->text().isEmpty();
    ui->messageTextLabel->setVisible(visible);
    ui->messageLabel->setVisible(visible);
}

void SendCoinsEntry::setFocus()
{
    ui->payTo->setFocus();
}

void SendCoinsEntry::updateDisplayUnit()
{
    if (model && model->getOptionsModel()) {
        ui->payAmount->setDisplayUnit(model->getOptionsModel()->getDisplayUnit());
    }
}

void SendCoinsEntry::changeEvent(QEvent* e)
{
    if (e->type() == QEvent::PaletteChange) {
        ui->addressBookButton->setIcon(platformStyle->SingleColorIcon(QStringLiteral(":/icons/address-book")));
        ui->pasteButton->setIcon(platformStyle->SingleColorIcon(QStringLiteral(":/icons/editpaste")));
        ui->deleteButton->setIcon(platformStyle->SingleColorIcon(QStringLiteral(":/icons/remove")));
    }

    QWidget::changeEvent(e);
}

bool SendCoinsEntry::updateLabel(const QString &address)
{
    if(!model)
        return false;

    // Fill in label from address book, if address has an associated label
    QString associatedLabel = model->getAddressTableModel()->labelForAddress(address);
    if(!associatedLabel.isEmpty())
    {
        ui->addAsLabel->setText(associatedLabel);
        return true;
    }

    return false;
}
