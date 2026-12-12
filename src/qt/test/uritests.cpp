// Copyright (c) 2009-2020 The Bitcoin Core developers
// Copyright (c) 2014-2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include <qt/test/uritests.h>

#include <digidollar/paymentlink.h>
#include <qt/guiutil.h>
#include <qt/paymentlink.h>
#include <qt/walletmodel.h>

#include <QUrl>

void URITests::uriTests()
{
    SendCoinsRecipient rv;
    QUrl uri;
    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?req-dontexist="));
    QVERIFY(!GUIUtil::parseDigiByteURI(uri, &rv));

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?dontexist="));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.label == QString());
    QVERIFY(rv.amount == 0);

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?label=Wikipedia Example Address"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.label == QString("Wikipedia Example Address"));
    QVERIFY(rv.amount == 0);

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=0.001"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.label == QString());
    QVERIFY(rv.amount == 100000);

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=1.001"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.label == QString());
    QVERIFY(rv.amount == 100100000);

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=100&label=Wikipedia Example"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.amount == 10000000000LL);
    QVERIFY(rv.label == QString("Wikipedia Example"));

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?message=Wikipedia Example Address"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.label == QString());

    QVERIFY(GUIUtil::parseDigiByteURI("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?message=Wikipedia Example Address", &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.label == QString());

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?req-message=Wikipedia Example Address"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));

    // Commas in amounts are not allowed.
    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=1,000&label=Wikipedia Example"));
    QVERIFY(!GUIUtil::parseDigiByteURI(uri, &rv));

    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=1,000.0&label=Wikipedia Example"));
    QVERIFY(!GUIUtil::parseDigiByteURI(uri, &rv));

    // There are two amount specifications. The last value wins.
    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=100&amount=200&label=Wikipedia Example"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.amount == 20000000000LL);
    QVERIFY(rv.label == QString("Wikipedia Example"));

    // The first amount value is correct. However, the second amount value is not valid. Hence, the URI is not valid.
    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=100&amount=1,000&label=Wikipedia Example"));
    QVERIFY(!GUIUtil::parseDigiByteURI(uri, &rv));

    // Test label containing a question mark ('?').
    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=100&label=?"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.amount == 10000000000LL);
    QVERIFY(rv.label == QString("?"));

    // Escape sequences are not supported.
    uri.setUrl(QString("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?amount=100&label=%3F"));
    QVERIFY(GUIUtil::parseDigiByteURI(uri, &rv));
    QVERIFY(rv.address == QString("175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W"));
    QVERIFY(rv.amount == 10000000000LL);
    QVERIFY(rv.label == QString("%3F"));
}

void URITests::digiDollarLinks()
{
    using namespace DigiDollar;
    const std::string address{"RD1aHLbY2KTgFifZmF2hQiVNYcUkw5YCZkfEw4L7yErkV35nFtZN"};
    const std::string base{"digidollar:" + address};
    const std::string details{"?amount=1000.00&label=Rent%20for%20Dec%202026&message=%E2%82%AC%20%26%20%23%3F"};
    auto link = ParsePaymentLink(base + details);
    QVERIFY(link && link->amount_cents == 100000);
    QVERIFY(link->address == address && link->label == "Rent for Dec 2026");
    QVERIFY(link->message == "\xe2\x82\xac & #?");
    QVERIFY(FormatPaymentQuery(*link) == details);
    QVERIFY(FormatPaymentLink(*link) == base + details);
    link = ParsePaymentLink(base + "?label=A%2BB&amount=123.45000000");
    QVERIFY(link && link->amount_cents == 12345 && link->label == "A+B");
    QVERIFY(FormatPaymentLink(*link) == base + "?amount=123.45&label=A%2BB");
    link = ParsePaymentLink(base);
    QVERIFY(link && !link->amount_cents && FormatPaymentLink(*link) == base);
    QVERIFY(ParsePaymentLink(base + "?amount=1"));
    QVERIFY(ParsePaymentLink(base + "?amount=100000.00"));
    QVERIFY(!ParsePaymentLink("digidollar:invalid"));
    for (const auto* query : {"amount=0.99", "amount=100000.01", "amount=1.001", "amount=1e2",
                             "amount=1&%61mount=2", "amount=-1", "amount=", "amount=1&",
                             "label=%", "label=%00", "message=%FF", "label=%C0%AF", "label=A#B",
                             "req-unknown=1", "unknown=2"}) {
        QVERIFY2(!ParsePaymentLink(base + "?" + query), query);
    }
    link->amount_cents = 99;
    QVERIFY(!FormatPaymentLink(*link));
    link->amount_cents.reset();
    link->message.assign(MAX_PAYMENT_LINK_BYTES, 'x');
    QVERIFY(!FormatPaymentLink(*link));
}

void URITests::walletPaymentLinks()
{
    const QString prefix = QStringLiteral("digibyte:175tWpb8K1S7NmH4Zx6rewF9WQrcZv245W?");
    SendCoinsRecipient recipient;
    QVERIFY(PaymentLinks::ParseDigiByte(prefix + "amount=1000.00000000&label=Rent%20for%20Dec%202026&message=A%26B%3F", recipient));
    QCOMPARE(recipient.amount, 1000 * COIN);
    QCOMPARE(recipient.label, QStringLiteral("Rent for Dec 2026"));
    QCOMPARE(recipient.message, QStringLiteral("A&B?"));
    for (const auto* query : {"amount=1&amount=2", "amount=1&req-amount=2", "amount=0", "amount=-1",
                             "label=%zz", "label=%FF", "amount=1.000000001", "req-unknown=1"}) {
        QVERIFY2(!PaymentLinks::ParseDigiByte(prefix + query, recipient), query);
        QCOMPARE(recipient.amount, 1000 * COIN);
    }
}
