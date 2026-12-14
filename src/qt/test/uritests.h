// Copyright (c) 2014-2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#ifndef DIGIBYTE_QT_TEST_URITESTS_H
#define DIGIBYTE_QT_TEST_URITESTS_H

#include <QObject>
#include <QTest>

class URITests : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void uriTests();
    void digiDollarLinks();
    void walletPaymentLinks();
    void queuedPaymentLinks();
};

#endif // DIGIBYTE_QT_TEST_URITESTS_H
