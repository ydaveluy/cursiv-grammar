# Order entry and monthly sales report for a small wholesale business.

DATABASE stores

GLOBALS
    DEFINE g_user      CHAR(8),
           g_today     DATE,
           g_changed   SMALLINT
END GLOBALS

MAIN
    DEFINE choice_count INTEGER

    DEFER INTERRUPT
    OPTIONS
        PROMPT LINE 22,
        INPUT WRAP

    LET g_today = TODAY
    LET g_user = "clerk"
    LET choice_count = 0

    WHENEVER ERROR CONTINUE
    CALL prepare_statements()
    WHENEVER ERROR STOP

    MENU "Orders"
        COMMAND "New"
            CALL new_order()
            LET choice_count = choice_count + 1
        COMMAND "Query"
            CALL query_orders()
        COMMAND "Report"
            CALL monthly_report()
        COMMAND "Exit"
            EXIT MENU
    END MENU

    DISPLAY "Actions this session: ", choice_count
END MAIN

# Statements used by more than one screen.
FUNCTION prepare_statements()
    DEFINE query_text CHAR(512)

    LET query_text = "SELECT COUNT(*) FROM orders ",
                     "WHERE customer_num = ?"
    PREPARE p_count FROM query_text

    LET query_text = "UPDATE product SET in_stock = in_stock - ? ",
                     "WHERE product_code = ?"
    PREPARE p_reserve FROM query_text
END FUNCTION

FUNCTION new_order()
    DEFINE order_rec RECORD
               order_num     INTEGER,
               customer_num  INTEGER,
               company       CHAR(30),
               order_date    DATE,
               ship_charge   DECIMAL(8,2)
           END RECORD
    DEFINE items ARRAY[20] OF RECORD
               product_code  CHAR(6),
               quantity      SMALLINT,
               unit_price    DECIMAL(8,2),
               line_total    DECIMAL(10,2)
           END RECORD
    DEFINE i, item_count SMALLINT,
           order_total   DECIMAL(10,2),
           credit_limit  DECIMAL(10,2),
           answer        CHAR(1)

    INITIALIZE order_rec TO NULL
    LET order_rec.order_date = g_today
    LET order_rec.ship_charge = 0

    INPUT BY NAME order_rec.customer_num, order_rec.order_date,
                  order_rec.ship_charge

    IF order_rec.customer_num IS NULL THEN
        ERROR "A customer number is required"
        RETURN
    END IF

    SELECT company, credit_limit
      INTO order_rec.company, credit_limit
      FROM customer
     WHERE customer_num = order_rec.customer_num

    IF sqlca.sqlcode = NOTFOUND THEN
        ERROR "Unknown customer ", order_rec.customer_num
        RETURN
    END IF

    DISPLAY BY NAME order_rec.company

    LET item_count = 0
    LET order_total = 0

    FOR i = 1 TO 20
        PROMPT "Product code (blank to finish): " FOR items[i].product_code
        IF items[i].product_code IS NULL THEN
            EXIT FOR
        END IF

        PROMPT "Quantity: " FOR items[i].quantity
        LET items[i].unit_price = price_of(items[i].product_code, items[i].quantity)

        IF items[i].unit_price IS NULL THEN
            ERROR "No such product, or not enough in stock"
            CONTINUE FOR
        END IF

        EXECUTE p_reserve USING items[i].quantity, items[i].product_code
        LET items[i].line_total = items[i].quantity * items[i].unit_price
        LET order_total = order_total + items[i].line_total
        LET item_count = item_count + 1
        DISPLAY "Total so far: ", order_total USING "###,##&.&&" AT 20,2
    END FOR

    IF item_count = 0 THEN
        MESSAGE "Order abandoned: no items"
        RETURN
    END IF

    IF order_total + order_rec.ship_charge > credit_limit THEN
        PROMPT "Over the credit limit. Save anyway (y/n)? " FOR CHAR answer
        IF answer <> "y" AND answer <> "Y" THEN
            RETURN
        END IF
    END IF

    CALL save_order(order_rec.customer_num, order_rec.order_date,
                    order_rec.ship_charge, order_total)
        RETURNING order_rec.order_num

    IF order_rec.order_num > 0 THEN
        MESSAGE "Order ", order_rec.order_num, " saved"
        LET g_changed = TRUE
    END IF
END FUNCTION

# Returns the price of a product, with a discount for large quantities.
FUNCTION price_of(code, wanted)
    DEFINE code    CHAR(6),
           wanted  SMALLINT,
           price   DECIMAL(8,2),
           stock   INTEGER

    SELECT unit_price, in_stock
      INTO price, stock
      FROM product
     WHERE product_code = code

    IF sqlca.sqlcode <> 0 OR stock < wanted THEN
        RETURN NULL
    END IF

    CASE
        WHEN wanted >= 100
            LET price = price * 0.90
        WHEN wanted >= 25
            LET price = price * 0.95
        OTHERWISE
            LET price = price
    END CASE

    RETURN price
END FUNCTION

FUNCTION save_order(cust, ordered, charge, total)
    DEFINE cust     INTEGER,
           ordered  DATE,
           charge   DECIMAL(8,2),
           total    DECIMAL(10,2),
           new_num  INTEGER

    WHENEVER ERROR CONTINUE
    BEGIN WORK

    INSERT INTO orders (order_num, customer_num, order_date, ship_charge, amount)
        VALUES (0, cust, ordered, charge, total)

    IF sqlca.sqlcode < 0 THEN
        ROLLBACK WORK
        ERROR "The order could not be saved: ", sqlca.sqlcode
        LET new_num = 0
    ELSE
        LET new_num = sqlca.sqlerrd[2]
        UPDATE customer
           SET last_order = ordered
         WHERE customer_num = cust
        COMMIT WORK
    END IF

    WHENEVER ERROR STOP
    RETURN new_num
END FUNCTION

FUNCTION query_orders()
    DEFINE where_part   CHAR(300),
           query_text   CHAR(600),
           found        SMALLINT
    DEFINE row_rec RECORD
               order_num    INTEGER,
               company      CHAR(30),
               order_date   DATE,
               amount       DECIMAL(10,2)
           END RECORD

    CONSTRUCT BY NAME where_part ON order_num, company, order_date, amount

    IF int_flag THEN
        LET int_flag = FALSE
        MESSAGE "Query cancelled"
        RETURN
    END IF

    LET query_text = "SELECT o.order_num, c.company, o.order_date, o.amount ",
                     "FROM orders o, customer c ",
                     "WHERE o.customer_num = c.customer_num AND ",
                     where_part CLIPPED,
                     " ORDER BY o.order_date DESC"

    PREPARE p_orders FROM query_text
    DECLARE c_orders CURSOR FOR p_orders

    LET found = 0
    FOREACH c_orders INTO row_rec.*
        LET found = found + 1
        DISPLAY row_rec.order_num, " ", row_rec.company CLIPPED, " ",
                row_rec.order_date, " ", row_rec.amount
        IF found >= 15 THEN
            EXIT FOREACH
        END IF
    END FOREACH

    IF found = 0 THEN
        MESSAGE "No order matches"
    END IF
    FREE c_orders
END FUNCTION

FUNCTION monthly_report()
    DEFINE sale RECORD
               region     CHAR(12),
               company    CHAR(30),
               order_num  INTEGER,
               amount     DECIMAL(10,2)
           END RECORD
    DEFINE first_day DATE

    LET first_day = MDY(MONTH(g_today), 1, YEAR(g_today))

    DECLARE c_sales CURSOR FOR
        SELECT c.region, c.company, o.order_num, o.amount
          FROM customer c, orders o
         WHERE c.customer_num = o.customer_num
           AND o.order_date >= first_day
         ORDER BY c.region, c.company, o.order_num

    START REPORT sales_report TO "sales.txt"
    FOREACH c_sales INTO sale.*
        OUTPUT TO REPORT sales_report(sale.*)
    END FOREACH
    FINISH REPORT sales_report

    MESSAGE "Report written to sales.txt"
END FUNCTION

REPORT sales_report(r)
    DEFINE r RECORD
               region     CHAR(12),
               company    CHAR(30),
               order_num  INTEGER,
               amount     DECIMAL(10,2)
           END RECORD

    OUTPUT
        TOP MARGIN 1
        BOTTOM MARGIN 2
        PAGE LENGTH 60

    ORDER EXTERNAL BY r.region, r.company

    FORMAT
        PAGE HEADER
            PRINT COLUMN 25, "Monthly sales by region"
            PRINT COLUMN 1, "Page ", PAGENO USING "<<<",
                  COLUMN 50, TODAY USING "yyyy-mm-dd"
            SKIP 1 LINE

        BEFORE GROUP OF r.region
            NEED 4 LINES
            PRINT "Region: ", r.region CLIPPED

        ON EVERY ROW
            PRINT COLUMN 5, r.company,
                  COLUMN 40, r.order_num USING "######",
                  COLUMN 50, r.amount USING "###,##&.&&"

        AFTER GROUP OF r.company
            PRINT COLUMN 38, "subtotal",
                  COLUMN 50, GROUP SUM(r.amount) USING "###,##&.&&"

        AFTER GROUP OF r.region
            PRINT COLUMN 1, "Orders in region: ", GROUP COUNT(*) USING "<<<&"
            SKIP 1 LINE

        ON LAST ROW
            SKIP 2 LINES
            PRINT COLUMN 1, "Grand total: ", SUM(r.amount) USING "#,###,##&.&&"
            PRINT COLUMN 1, "Average order: ", AVG(r.amount) USING "###,##&.&&"
END REPORT
