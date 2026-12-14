// Copyright (c) 2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef DIGIBYTE_DIGIDOLLAR_PAYMENTLINK_H
#define DIGIBYTE_DIGIDOLLAR_PAYMENTLINK_H

#include <digidollar/paymentquery.h>

namespace DigiDollar {

/** These helpers are network independent. Callers must validate the address on the active chain. */
std::optional<PaymentLink> ParsePaymentLink(std::string_view uri);
std::optional<std::string> FormatPaymentLink(const PaymentLink& request);

} // namespace DigiDollar

#endif // DIGIBYTE_DIGIDOLLAR_PAYMENTLINK_H
