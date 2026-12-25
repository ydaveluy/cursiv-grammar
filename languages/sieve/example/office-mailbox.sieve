# Mail filter of a shared office account.
# Order matters: discard the obvious junk first, then sort what is left,
# and answer only the messages that reach the inbox.

require ["fileinto", "reject", "envelope", "vacation", "variables",
         "imap4flags", "date", "relational", "comparator-i;ascii-numeric",
         "body", "copy", "mailbox", "subaddress", "regex"];

/*
 * Server side checks. The scanner adds X-Spam-Score (0 to 15) and
 * X-Virus-Status before the message reaches this script.
 */
if header :contains "X-Virus-Status" "Infected" {
    discard;
    stop;
}

if header :value "ge" :comparator "i;ascii-numeric" "X-Spam-Score" "10" {
    fileinto :create "Junk/Certain";
    stop;
} elsif header :value "ge" :comparator "i;ascii-numeric" "X-Spam-Score" "6" {
    addflag "\\Seen";
    fileinto :create "Junk/Probable";
    stop;
}

# Senders we never want to hear from again.
if address :is :all "from" ["offers@deals.example.net",
                            "no-reply@raffle.example.org",
                            "winner@prizes.example.org"] {
    reject "This mailbox does not accept advertising.";
    stop;
}

# Very large messages are refused with an explanation.
if size :over 25M {
    reject text:
Your message is larger than 25 MB and was not delivered.
Please share large files with a link instead of an attachment.
..
A line with a single dot above is kept as text.
.
;
    stop;
}

# Invoices go to accounting, and a copy stays here when marked urgent.
if anyof (header :contains "subject" ["invoice", "facture", "rechnung"],
          body :text :contains "payment due",
          address :is "from" "billing@supplier.example.com") {
    if header :contains "subject" ["urgent", "overdue", "reminder"] {
        addflag "\\Flagged";
        redirect :copy "accounting@example.com";
        fileinto :create "Accounting/Urgent";
    } else {
        fileinto :create "Accounting/Invoices";
    }
    stop;
}

# Support requests carry a ticket number in the subject, as in "[TCK-1042]".
if header :regex "subject" "\\[TCK-([0-9]+)\\]" {
    set "ticket" "${1}";
    fileinto :create "Support/Ticket ${ticket}";
    stop;
}

# Plus addressing: office+garden@example.com is filed under Lists/garden.
if envelope :detail :matches "to" "*" {
    set :lower :upperfirst "detail" "${1}";
    if not string :is "${detail}" "" {
        fileinto :create "Lists/${detail}";
        stop;
    }
}

# Mailing lists, by List-Id.
if header :matches "list-id" "*<*.lists.example.org>*" {
    set :lower "list" "${2}";
    fileinto :create "Lists/${list}";
    stop;
} elsif exists ["list-unsubscribe", "list-post"] {
    fileinto :create "Newsletters";
    stop;
}

# Monitoring mail: keep failures in the inbox, archive the rest by year.
if address :domain :is "from" "monitoring.example.com" {
    if header :contains "subject" ["FAILED", "DOWN", "CRITICAL"] {
        addflag ["\\Flagged", "$label1"];
        keep;
    } else {
        if date :matches "received" "year" "*" {
            set "year" "${1}";
        }
        fileinto :create "Monitoring/${year}";
    }
    stop;
}

# Mail received outside office hours is marked for the morning.
if anyof (date :value "lt" "received" "hour" "08",
          date :value "ge" "received" "hour" "18",
          date :is "received" "weekday" ["0", "6"]) {
    addflag "$after-hours";
}

# Team members, and the managers whose mail should stand out.
if address :localpart :is "from" ["director", "manager"] {
    addflag "\\Flagged";
} elsif allof (address :domain :is "from" "example.com",
               not header :contains "subject" "out of office") {
    fileinto :create "Team";
    stop;
}

# Holiday reply, sent once every seven days to each correspondent.
if allof (currentdate :value "ge" "date" "2026-12-21",
          currentdate :value "le" "date" "2027-01-04",
          not header :contains "precedence" ["bulk", "list", "junk"],
          not exists "auto-submitted") {
    vacation :days 7
             :subject "Office closed for the winter holidays"
             :addresses ["office@example.com", "info@example.com"]
             text:
Hello,

Our office is closed until the 4th of January.
Urgent support requests can be sent to support@example.com.

Best regards,
The office team
.
;
}

# Everything else stays in the inbox.
keep;
