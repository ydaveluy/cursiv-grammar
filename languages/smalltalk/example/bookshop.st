"A workspace script for a small bookshop: stock, orders and a few reports.
 Select it all and evaluate, or go through it block by block."

| stock prices orders customers log total report restock best names
  lineFor grandTotal tax classify queue served visitors histogram words
  sentence vowels primes sieve matrix transpose account withdraw |

"---- stock ---------------------------------------------------------------"

stock := Dictionary new.
stock at: #mosses put: 4;
      at: #tides put: 0;
      at: #gardener put: 12;
      at: #bridges put: 1;
      at: #signals put: 7;
      at: #engines put: 3.

prices := #{ #mosses -> 18.5. #tides -> 22. #gardener -> 9.95.
             #bridges -> 34. #signals -> 15.25. #engines -> 27.5 }.

log := OrderedCollection new.
log add: 'opened'; add: 'stock loaded'; yourself.

restock := [:title :amount |
    stock at: title put: (stock at: title ifAbsent: [0]) + amount.
    log add: 'restocked ' , title asString , ' x' , amount printString].

stock keysAndValuesDo: [:title :count |
    count < 2 ifTrue: [restock value: title value: 5 - count]].

"---- orders ---------------------------------------------------------------"

customers := #('Imre' 'Noor' 'Pascal' 'Wanda' 'Ogun').

orders := {
    Array with: 'Imre' with: #mosses with: 2.
    Array with: 'Noor' with: #gardener with: 1.
    Array with: 'Pascal' with: #signals with: 3.
    Array with: 'Wanda' with: #tides with: 1.
    Array with: 'Imre' with: #bridges with: 1.
    Array with: 'Ogun' with: #engines with: 4 }.

lineFor := [:order | | who title quantity available |
    who := order at: 1.
    title := order at: 2.
    quantity := order at: 3.
    available := stock at: title.
    quantity > available
        ifTrue: [
            log add: who , ' waits for ' , title asString.
            0 ]
        ifFalse: [
            stock at: title put: available - quantity.
            (prices at: title) * quantity ]].

grandTotal := orders inject: 0 into: [:sum :order | sum + (lineFor value: order)].

tax := [:amount | (amount * 0.055) roundTo: 0.01].
total := grandTotal + (tax value: grandTotal).

Transcript
    cr;
    show: 'Takings before tax: ' , grandTotal printString;
    cr;
    show: 'With tax: ' , total printString;
    cr.

"---- reports --------------------------------------------------------------"

report := WriteStream on: String new.
report nextPutAll: 'Stock on hand'; cr.
(stock keys asSortedCollection: [:a :b | a <= b]) do: [:title |
    report
        nextPutAll: title asString;
        nextPut: $:;
        space;
        print: (stock at: title);
        cr].
Transcript show: report contents.

best := stock keys
    detectMax: [:each | (stock at: each) * (prices at: each)].

names := customers
    select: [:each | orders anySatisfy: [:o | (o at: 1) = each]]
    thenCollect: [:each | each asUppercase].

classify := [:count |
    count = 0
        ifTrue: [#empty]
        ifFalse: [count < 5
            ifTrue: [#low]
            ifFalse: [#plenty]]].

histogram := Bag new.
stock values do: [:each | histogram add: (classify value: each)].

"---- the queue at the counter ---------------------------------------------"

queue := LinkedList new.
visitors := 1.
[visitors <= 10] whileTrue: [
    queue addLast: visitors.
    visitors := visitors + 1].

served := 0.
[queue isEmpty] whileFalse: [
    | next |
    next := queue removeFirst.
    served := served + 1.
    next \\ 3 = 0 ifTrue: [log add: 'bonus bookmark for ' , next printString]].

1 to: 3 do: [:i | log add: 'till ' , i printString , ' closed'].
10 to: 1 by: -3 do: [:i | Transcript show: i printString; show: ' '].

"---- a few odds and ends --------------------------------------------------"

sentence := 'the quick brown fox jumps over the lazy dog'.
words := sentence substrings: ' '.
vowels := (sentence select: [:c | 'aeiou' includes: c]) size.

sieve := Array new: 100 withAll: true.
primes := OrderedCollection new.
2 to: 100 do: [:i |
    (sieve at: i) ifTrue: [
        primes add: i.
        i * i to: 100 by: i do: [:j | sieve at: j put: false]]].

matrix := #( (1 2 3) (4 5 6) (7 8 9) ).
transpose := (1 to: 3) collect: [:col |
    (1 to: 3) collect: [:row | (matrix at: row) at: col]].

account := 250.
withdraw := [:amount |
    amount > account
        ifTrue: [Error signal: 'insufficient funds']
        ifFalse: [account := account - amount]].

[withdraw value: 100.
 withdraw value: 500]
    on: Error
    do: [:ex | log add: ex messageText].

[stock at: #missing] ifCurtailed: [log add: 'curtailed'].

Transcript show: (log inject: '' into: [:all :line | all , line , '; ']); cr.

^{ total.
   best.
   names asArray.
   histogram occurrencesOf: #low.
   served.
   words size -> vowels.
   primes last: 5.
   transpose.
   account.
   #(16rFF -3 2.5e2 $a #at:put: #plain 'quoted ''twice''' (nil true false)).
   thisContext class == self class }
