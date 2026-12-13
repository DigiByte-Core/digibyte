// Copyright (c) 2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef DIGIBYTE_QT_PAYMENTLINK_H
#define DIGIBYTE_QT_PAYMENTLINK_H

#include <base58.h>
#include <digidollar/paymentlink.h>
#include <qt/guiutil.h>
#include <qt/sendcoinsrecipient.h>

#include <QAbstractButton>
#include <QApplication>
#include <QClipboard>
#include <QKeyEvent>
#include <QLineEdit>
#include <QUrlQuery>

namespace PaymentLinks {

/** This draft is shared only on explicit user action. Keep it out of wallet and transaction data. */
QWidget* CreateSenderMessage(QWidget* parent);
void ClearSenderMessage(QWidget* row);

inline bool IsDigiDollar(const QString& text)
{
    return text.startsWith(QLatin1String("digidollar:"), Qt::CaseInsensitive);
}

inline bool IsSupported(const QString& text)
{
    return IsDigiDollar(text) || text.startsWith(QLatin1String("digibyte:"), Qt::CaseInsensitive);
}

inline std::optional<DigiDollar::PaymentLink> ParseDigiDollar(const QString& text)
{
    if (!IsDigiDollar(text)) return std::nullopt;
    auto link = DigiDollar::ParsePaymentLink("digidollar:" + text.mid(DigiDollar::PAYMENT_SCHEME.size()).toStdString());
    if (!link || !CDigiDollarAddress::IsValidDigiDollarAddressForCurrentNetwork(link->address)) return std::nullopt;
    return link;
}

/** Preserve the general URI parser's compatibility semantics outside the payment UI. */
inline bool ParseDigiByte(const QString& text, SendCoinsRecipient& out)
{
    const QUrl url(text, QUrl::StrictMode);
    SendCoinsRecipient recipient;
    if (url.hasFragment() || !url.authority().isEmpty() || !GUIUtil::parseDigiByteURI(url, &recipient) ||
        recipient.address.isEmpty() || !MoneyRange(recipient.amount)) return false;

    bool has_amount{false};
    const auto items = QUrlQuery(url).queryItems(QUrl::FullyEncoded);
    for (const auto& item : items) {
        QString key = QUrl::fromPercentEncoding(item.first.toLatin1());
        if (key.startsWith("req-")) key.remove(0, 4);
        const QByteArray bytes = QByteArray::fromPercentEncoding(item.second.toLatin1());
        const QString value = QString::fromUtf8(bytes);
        if (value.toUtf8() != bytes || value.contains(QChar::Null)) return false;
        if (key == "amount") {
            if (has_amount || recipient.amount <= 0 || value.isEmpty()) return false;
            for (const auto ch : value) {
                if (ch != '.' && (ch < '0' || ch > '9')) return false;
            }
            has_amount = true;
        } else if (key == "label") {
            recipient.label = value;
        } else if (key == "message") {
            recipient.message = value;
        }
    }
    out = recipient;
    return true;
}

/** Intercept a whole URI before address validators strip punctuation. Ordinary
 *  clipboard edits still use QLineEdit's cursor, selection and undo behavior. */
class PasteFilter final : public QObject
{
public:
    PasteFilter(QLineEdit* edit, QAbstractButton* button) : QObject(edit), m_button(button)
    {
        edit->installEventFilter(this);
        button->setToolTip(QApplication::translate("PaymentLinks", "Paste address or payment link"));
    }

    bool eventFilter(QObject*, QEvent* event) override
    {
        if (event->type() != QEvent::KeyPress || !static_cast<QKeyEvent*>(event)->matches(QKeySequence::Paste)) return false;
        if (!QApplication::clipboard()->text().contains(':')) return false;
        m_button->click();
        return true;
    }

private:
    QAbstractButton* const m_button;
};

} // namespace PaymentLinks

#endif // DIGIBYTE_QT_PAYMENTLINK_H
