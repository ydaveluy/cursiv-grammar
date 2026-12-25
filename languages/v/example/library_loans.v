// A small lending library: members borrow books, late returns cost a fee.
module main

import os
import strings

const loan_days = 21
const daily_fee = 25
const max_loans = 3
const shelf_names = ['fiction', 'history', 'science', 'travel']

/* A book is identified by its number.
   The same title may exist in several copies. */
enum Status {
	available
	lent
	reserved
	lost
}

enum EventKind {
	borrow
	give_back
	reserve
	report_lost
}

struct Book {
	id    int
	title string
	author string
	shelf string
mut:
	status  Status
	holder  int
	due_day int
}

struct Member {
	id   int
	name string
mut:
	loans  []int
	owed   int
	active bool
}

struct Event {
	day    int
	kind   EventKind
	member int
	book   int
}

interface Describer {
	describe() string
}

struct Library {
mut:
	books   map[int]Book
	members map[int]Member
	log     []string
	queue   map[int][]int
}

fn (b Book) describe() string {
	return '${b.id}: ${b.title} by ${b.author} (${b.shelf})'
}

fn (m Member) describe() string {
	state := if m.active { 'active' } else { 'closed' }
	return '${m.name}, ${state}, ${m.loans.len} loan(s), owes ${money(m.owed)}'
}

fn money(cents int) string {
	units := cents / 100
	rest := cents % 100
	if rest < 10 {
		return '${units}.0${rest}'
	}
	return '${units}.${rest}'
}

fn late_fee(due int, today int) int {
	late := today - due
	return match true {
		late <= 0 { 0 }
		late <= 7 { late * daily_fee }
		else { 7 * daily_fee + (late - 7) * daily_fee * 2 }
	}
}

fn (mut lib Library) add_book(id int, title string, author string, shelf string) {
	lib.books[id] = Book{
		id: id
		title: title
		author: author
		shelf: shelf
		status: .available
	}
}

fn (mut lib Library) add_member(id int, name string) {
	lib.members[id] = Member{
		id: id
		name: name
		loans: []int{}
		active: true
	}
}

fn (mut lib Library) note(day int, text string) {
	lib.log << 'day ${day}: ${text}'
}

fn (mut lib Library) borrow(day int, member_id int, book_id int) bool {
	if member_id !in lib.members || book_id !in lib.books {
		lib.note(day, 'unknown member or book')
		return false
	}
	mut member := lib.members[member_id]
	mut book := lib.books[book_id]
	if !member.active {
		lib.note(day, '${member.name} has no active card')
		return false
	}
	if member.loans.len >= max_loans {
		lib.note(day, '${member.name} already holds ${max_loans} books')
		return false
	}
	match book.status {
		.available {}
		.reserved {
			if book.holder != member_id {
				lib.note(day, '${book.title} is reserved')
				return false
			}
		}
		.lent, .lost {
			lib.note(day, '${book.title} cannot be lent')
			return false
		}
	}
	book.status = .lent
	book.holder = member_id
	book.due_day = day + loan_days
	member.loans << book_id
	lib.books[book_id] = book
	lib.members[member_id] = member
	lib.note(day, '${member.name} borrows ${book.title}')
	return true
}

fn (mut lib Library) give_back(day int, member_id int, book_id int) bool {
	mut book := lib.books[book_id]
	if book.status != .lent || book.holder != member_id {
		lib.note(day, 'nothing to return')
		return false
	}
	mut member := lib.members[member_id]
	fee := late_fee(book.due_day, day)
	member.owed += fee
	member.loans = member.loans.filter(it != book_id)
	book.status = .available
	book.holder = 0
	// The first member waiting gets the book next.
	if book_id in lib.queue && lib.queue[book_id].len > 0 {
		next := lib.queue[book_id][0]
		lib.queue[book_id].delete(0)
		book.status = .reserved
		book.holder = next
	}
	lib.books[book_id] = book
	lib.members[member_id] = member
	lib.note(day, '${member.name} returns ${book.title}, fee ${money(fee)}')
	return true
}

fn (mut lib Library) reserve(day int, member_id int, book_id int) {
	mut book := lib.books[book_id]
	if book.status == .available {
		book.status = .reserved
		book.holder = member_id
		lib.books[book_id] = book
	} else {
		lib.queue[book_id] << member_id
	}
	lib.note(day, 'reservation of ${book.title}')
}

fn (mut lib Library) lose(day int, member_id int, book_id int) {
	mut book := lib.books[book_id]
	mut member := lib.members[member_id]
	book.status = .lost
	member.owed += 1500
	member.loans = member.loans.filter(it != book_id)
	if member.owed > 2000 {
		member.active = false
	}
	lib.books[book_id] = book
	lib.members[member_id] = member
	lib.note(day, '${member.name} lost ${book.title}')
}

fn (mut lib Library) apply(event Event) {
	match event.kind {
		.borrow { lib.borrow(event.day, event.member, event.book) }
		.give_back { lib.give_back(event.day, event.member, event.book) }
		.reserve { lib.reserve(event.day, event.member, event.book) }
		.report_lost { lib.lose(event.day, event.member, event.book) }
	}
}

fn (lib Library) count_by_shelf() map[string]int {
	mut counts := map[string]int{}
	for _, book in lib.books {
		if book.status != .lost {
			counts[book.shelf]++
		}
	}
	return counts
}

fn (lib Library) report(today int) string {
	mut out := strings.new_builder(1024)
	out.writeln('Report for day ${today}')
	counts := lib.count_by_shelf()
	for shelf in shelf_names {
		out.writeln('  ${shelf}: ${counts[shelf]}')
	}
	mut total := 0
	for _, member in lib.members {
		out.writeln('  ' + member.describe())
		total += member.owed
	}
	for _, book in lib.books {
		if book.status == .lent && book.due_day < today {
			days := today - book.due_day
			out.writeln('  overdue ${days} day(s): ${book.describe()}')
		}
	}
	out.writeln('Outstanding fees: ${money(total)}')
	return out.str()
}

fn seeded_library() Library {
	mut lib := Library{}
	titles := ['The Quiet Harbour', 'Rivers of Salt', 'A Short Sky', 'Maps and Mules',
		'Seven Winters', 'The Copper Road']
	authors := ['I. Moreau', 'T. Adeyemi', 'K. Lindqvist', 'R. Okafor', 'M. Sato', 'J. Varga']
	for i, title in titles {
		lib.add_book(100 + i, title, authors[i], shelf_names[i % shelf_names.len])
	}
	for i, name in ['Ada', 'Bruno', 'Chiara', 'Dmitri'] {
		lib.add_member(i + 1, name)
	}
	return lib
}

fn script() []Event {
	return [
		Event{1, .borrow, 1, 100},
		Event{1, .borrow, 2, 101},
		Event{2, .borrow, 3, 100},
		Event{3, .reserve, 3, 100},
		Event{4, .borrow, 1, 102},
		Event{5, .borrow, 1, 103},
		Event{6, .borrow, 1, 104},
		Event{30, .give_back, 1, 100},
		Event{31, .borrow, 3, 100},
		Event{33, .report_lost, 2, 101},
		Event{40, .give_back, 1, 102},
	]
}

fn main() {
	mut lib := seeded_library()
	for event in script() {
		lib.apply(event)
	}
	for line in lib.log {
		println(line)
	}
	report := lib.report(45)
	println(report)
	mut checksum := u32(0x811c9dc5)
	for c in report {
		checksum ^= u32(c)
		checksum *= 0x01000193
	}
	println('checksum ${checksum}')
	if os.args.len > 1 {
		os.write_file(os.args[1], report) or {
			eprintln('cannot write the report: ${err}')
			exit(1)
		}
	}
	println('done')
}
