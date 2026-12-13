# DigiByte and DigiDollar payment links

Use a single URI to request a payment from a wallet, invoice page or QR code.
Opening it fills a form in the selected wallet. The payer still reviews the
destination, amount and network fee and confirms the transaction.

## Link format

~~~
digibyte:ADDRESS?amount=1000.00000000&label=Rent%20for%20Dec%202026
digidollar:ADDRESS?amount=249.99&label=Example%20Shop&message=INV-2026-0042
~~~

Replace ADDRESS with a valid address for the asset and network. There are no
slashes after the scheme. An address alone requests an amount chosen by the
payer. Query fields are optional and can appear in any order.

| Field | Meaning |
| --- | --- |
| amount | Decimal units of the selected asset, with a period and no grouping, signs or exponents |
| label | Suggested recipient name |
| message | Invoice number or other payment reference |

Use positive DGB amounts with up to eight decimal places. For a single DD
transfer, request 1.00 through 100000.00 inclusive. Wallets should write two
decimal places for DD. Readers accept older values such as 123.45000000 when
the extra digits are all zero. A stored request outside the supported range
stays in the wallet and must be corrected before sharing.

Encode each text field separately as UTF-8. Percent-encode spaces as %20,
ampersands as %26, hash marks as %23 and literal percent signs as %25. Avoid
control characters. Never send multiple amounts. The wallet rejects unknown
required fields. For DGB it ignores unknown optional fields. For DD only the
three fields above are supported and duplicate keys are invalid. Keep a DD
link within 2048 encoded bytes. QR capacity can impose a smaller limit.

## Website integration

In HTML, escape query separators as &amp; in the attribute. In a QR code or
clipboard, use the actual URI with literal ampersands.

~~~html
<a href="digibyte:ADDRESS?amount=1000.00000000&amp;label=Example%20Shop">Pay with DigiByte</a>
<a href="digidollar:ADDRESS?amount=249.99&amp;label=Example%20Shop&amp;message=INV-42">Pay with DigiDollar</a>
~~~

The Windows installer, macOS app and Linux desktop packages advertise the
protocols. Browser prompts and default wallet choices depend on the operating
system. For an unpackaged build, use **File → Open URI** or paste the link.

## Wallet workflow

1. In Receive, create a request. Use **Copy Payment Link** or **Save QR Code**
   on the request. Both use the same URI.
2. Select the intended wallet and network. Paste a link with the clipboard
   button or the keyboard shortcut in either recipient field. The wallet
   selects the matching asset. Plain addresses still work.
3. Check all recipients before sending. The DGB form keeps other recipients
   and asks before replacing a payment to the same address. If the only row
   has an amount or label but no address, you can replace that draft or
   cancel to keep it. The form preserves a saved address book name and
   shows a conflicting link label separately.
   A suggested name for a new address can become an address book entry.
   A fixed DGB amount starts with fee subtraction off so the recipient gets
   the requested amount. You can change this before confirming.
4. DD displays the link text separately from the local transaction note.
   Cancelling replacement keeps the current draft. The privacy setting hides
   the DD invoice text.

A link does not authenticate a merchant or prove payment. Confirm the address
independently. Labels and messages are visible to anyone who can read the link,
including applications handling it. They are not sent as payment metadata on
the blockchain. Never include a secret in a link.
