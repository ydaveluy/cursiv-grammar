# A small shop: a catalog, an order queue and a few reports.
require "catalog_tools"

=begin
Prices are whole cents. Quantities are whole units.
The shop opens with a fixed stock and serves orders one by one.
=end

$SHOP = "Corner Hardware"
$TAX_PERCENT = 20
$DISCOUNT_LIMIT = 5000

# Stock, one slot per product
names = ["hammer", "saw", "screws", "nails", "paint", "gloves"]
prices = [1299, 1850, 420, 310, 2190, 650]
stock = [12, 7, 200, 180, 9, 30]
minimum = [5, 3, 50, 40, 8, 12]
sold = [0, 0, 0, 0, 0, 0]

# Orders, as product numbers and quantities
wanted = [0, 2, 4, 1, 5, 2, 3, 4, 0, 1]
amounts = [2, 25, 3, 1, 4, 60, 15, 8, 1, 9]
orders = 10

def line_total(price, amount)
  return price * amount
end

def with_tax(total)
  return total + total * $TAX_PERCENT / 100
end

def discount(total)
  result = 0
  if total > 5000
    result = total / 10
  elsif total > 2000
    result = total / 20
  elsif total > 1000
    result = total / 50
  else
    result = 0
  end
  return result
end

def clamp(number, low, high)
  if number < low
    number = low
  end
  if number > high
    number = high
  end
  return number
end

def in_stock?(left, asked)
  result = 0
  if left >= asked && asked > 0
    result = 1
  end
  return result
end

def digits(number)
  count = 1
  while number >= 10
    number /= 10
    count += 1
  end
  return count
end

def gcd(a, b)
  rest = 0
  while b != 0
    rest = a % b
    a = b
    b = rest
  end
  return a
end

def is_weekend(day)
  result = 0
  if (day % 7 == 5) || (day % 7 == 6)
    result = 1
  end
  return result
end

def average(total, count)
  result = 0
  if count > 0
    result = total / count
  end
  return result
end

# Price of a mixed bundle, with one unit free above ten
def bundle(price, amount)
  paid = amount
  if amount > 10
    paid = amount - 1
  end
  return line_total(price, paid)
end

puts "Welcome to " + $SHOP
puts "=" * 24

revenue = 0
refused = 0
served = 0

for(i = 0; i < orders; i += 1)
  item = wanted[i]
  amount = amounts[i]
  left = stock[item]
  price = prices[item]
  if in_stock?(left, amount) == 1
    total = line_total(price, amount)
    total -= discount(total)
    total = with_tax(total)
    stock[item] = left - amount
    sold[item] = sold[item] + amount
    revenue += total
    served += 1
    puts "served", item, amount, total
  else
    refused += 1
    puts "refused", item, amount, left
  end
end

puts "Orders served:", served
puts "Orders refused:", refused
puts "Revenue:", revenue

# What has to be ordered again
missing = []
count = 0
for i = 0; i < 6; i += 1
  left = stock[i]
  level = minimum[i]
  if left < level
    missing[count] = i
    count += 1
    puts "reorder", names[i], level * 2 - left
  end
end

unless count > 0
  puts "Nothing to reorder"
end

# The best seller
best = 0
most = 0
index = 0
while index < 6
  units = sold[index]
  if units > most
    most = units
    best = index
  end
  index += 1
end
puts "Best seller:", names[best], most

# Sort the stock levels, smallest first
levels = [0, 0, 0, 0, 0, 0]
for k = 0; k < 6; k += 1
  levels[k] = stock[k]
end

for(pass = 0; pass < 5; pass += 1)
  for j = 0; j < 5 - pass; j += 1
    first = levels[j]
    second = levels[j + 1]
    if first > second
      levels[j] = second
      levels[j + 1] = first
    end
  end
end

for k = 0; k < 6; k += 1
  puts levels[k]
end

# A rough forecast over two weeks
daily = 1500.0
growth = 1.05
forecast = 0.0
day = 0
while day < 14
  if is_weekend(day) == 1
    forecast += daily * 2.5
  else
    forecast += daily
  end
  daily = daily * growth
  day += 1
end
puts "Forecast:", forecast

# Bit flags of the departments that are short of goods
flags = 0
for k = 0; k < 6; k += 1
  left = stock[k]
  level = minimum[k]
  if left < level
    flags = flags | (1 << k)
  end
end
mask = flags & 63
high = mask >> 3
low = mask & 7
parity = (high ^ low) % 2
ready = not (mask > 0) and true
closed = false or !ready

power = 2 ** 10
power **= 1
ratio = gcd(1024, 360)
width = digits(revenue)
score = clamp(width * 12 + ratio, 0, 100)
note = nil

# End of day figures
mean = average(revenue, served)
dozen = bundle(prices[2], 12)
puts "Average order:", mean
puts "A dozen boxes of screws:", dozen

message = "Closing"
message += ' ' + 'time'
puts message, score, parity, power

retries = 3
attempts = 0
while attempts < 5
  attempts += 1
  if attempts < retries
    retry
  end
  if attempts == 4
    break
  end
end

pir
  $P0 = "end of day"
  $I0 = 1
end
