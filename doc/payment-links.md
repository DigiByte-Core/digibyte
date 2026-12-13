# DigiByte and DigiDollar payment links

Each payment link requests a payment to one address. Opening a link fills
in a draft in the selected wallet. Check the wallet, destination, amount
and network fee before confirming the transaction.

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

Use positive DGB amounts with up to eight decimal places. For each DD
recipient, request 1.00 through 100000.00 inclusive. Wallets should write two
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

### Receiving

1. Select the receiving wallet and open **Receive DGB** or **Receive $DD**.
2. Optionally enter a label, amount and message, then generate a new address.
   The fields clear and the preview shows the saved request.
3. Use **Copy Payment Link** to share the full request. **Copy Address**
   copies only the destination. In builds with QR support, you can also copy
   or save a QR code containing the same payment link.

DGB uses the wallet's selected address type and display unit. DD uses its
network's Taproot address format. You can enter DD as dollars or whole DD
cents. For example, 501 cents becomes `amount=5.01` in the link. A unit change
preserves the value and the wallet remembers the display preference.

### Managing saved requests

The history shows the date, label, message, amount and address. Select one
row to preview it, copy its details or use **Edit**. Editing preserves the
date and address. Share a fresh link after editing. Previously shared links
and QR codes still contain the original values.

Selecting several rows hides the preview and disables editing. Use **Show**
to open the selected requests or **Remove** to delete them from local history.
Removing a request leaves its address and any received payments intact.
Check the receiving wallet's transactions to verify payment.

### Sending

If several wallets are open, select the wallet you want to pay from. A link
selects the matching send form within that wallet. The address must match
the current network, and DD payments require DigiDollar to be active.

Paste a link into a recipient field in either send form using the clipboard
button or keyboard shortcut. Plain addresses still work. If the link omits
the amount, enter it before sending.

Pasting into an empty form fills the first row. If the only row contains a
positive amount but no address, the wallet asks before replacing it. The
same applies when a link targets an address already in the draft. **Cancel**
keeps the draft intact. For another destination, add a recipient manually
or paste another link. The wallet uses an empty row if available.

Check each recipient, the total and the fee. Each address may occur only
once per payment.

- For **DGB**, the wallet turns off fee subtraction for a fixed amount so
  the recipient gets the full amount. You can change this before confirming.
  The form preserves a saved address book name and shows a conflicting link
  label separately. A suggested name for a new address can become an address
  book entry.
- For **DD**, the wallet pays all recipients in one transfer. For example,
  5.01 DD and 2.09 DD to different addresses total 7.10 DD. You also need
  enough DGB in the sending wallet to cover the network fee.

### Messages and notes

| Text | Where it goes |
| --- | --- |
| Request message | Included in the payment link and its QR code. Shown to the payer. |
| Sender message | One draft per recipient. Before sending, use **Copy message** or, if available, **Show QR code** to share just the text. Replacing the recipient or clearing the form discards the draft. |
| Private note | One local note for the whole transaction, saved by the sending wallet. Excluded from links, QR codes and exported PSBTs. |

No text is automatically delivered to another wallet with a transfer.
Clipboard contents and saved images can remain available after the form clears.

A link does not authenticate a merchant or prove payment. Confirm the address
independently. Labels and messages are visible to anyone who can read the link,
including applications handling it. They are not sent as payment metadata on
the blockchain. Never include a secret in a link.
