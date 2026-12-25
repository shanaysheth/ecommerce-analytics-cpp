# E-commerce order analytics in C++

A command-line program that loads about 100,000 e-commerce orders from CSV files and answers questions about them: what a customer ordered and paid, how orders spread over months and countries, how people paid, which sellers earn the most and which product categories sell the most.

It uses its own dynamic array, linked list, hash table and merge sort in place of the standard containers and `std::sort`. `std::string`, streams and a few other standard utilities are used as usual.

## What it does

| Menu | Result |
|---|---|
| Look up a customer | City, country, orders, delivery dates and payments for a customer ID |
| Order insights | Orders by status, month, country or city |
| Payment insights | Total payments, the total without cancelled and unavailable orders, and a breakdown by payment type |
| Top sellers by revenue | The ten sellers with the highest revenue |
| Top product categories | The twenty categories with the most items sold |

Seller revenue is the sum of the prices of the seller's own order items. It excludes freight and items from cancelled or unavailable orders. Category counts include items from orders of every status.

## Design

The five files are read once. Records are kept in dynamic arrays, and hash tables map IDs to positions in them. Each customer holds a linked list of their orders and each order a linked list of its payments, so a lookup follows links and does not scan the data.

| Structure | Used for | Time |
|---|---|---|
| Dynamic array (`dynamic_array.h`) | Customers, orders, order items, analysis results | Index O(1); append O(1) amortised |
| Linked list (`linked_list.h`) | Orders per customer, payments per order, hash table chains | Append O(1); traversal O(n) |
| Hash table (`hash_table.h`) | ID lookups and grouping. Separate chaining, resizes above a load factor of 0.75 | Find and insert O(1) on average, O(n) at worst |
| Merge sort (`merge_sort.h`) | Ordering results. Stable | O(n log n), O(n) extra space |

| Operation | Time |
|---|---|
| Loading | Linear in the size of the files, on average |
| Customer lookup | O(1) on average to find the customer, then linear in their orders, plus sorting each order's payments |
| Orders by status or month | O(orders + g log g) for g groups |
| Orders by country or city | O(customers + g log g) |
| Payment summary | O(orders + payments + t log t) for t payment types |
| Seller ranking | O(items + s log s) for s sellers |
| Product categories | O(items + c log c) for c categories |

Money is stored as a whole number of cents, so totals are exact. The CSV reader handles empty fields, quoted fields, delimiters and line breaks inside quotes, and Windows line endings. It uses `;` or `,` according to the header line. Rows it cannot use are counted and the first few are reported with their line numbers.

## Results

From the full dataset. Every result was compared with a separate calculation in Python (`tools/crosscheck.py`) and matched. No currency is shown because the program does not assume one.

![Orders per month](docs/orders_by_month.svg)

| Measure | Value |
|---|---|
| Orders | 99,441 (96,478 delivered, 625 cancelled, 609 unavailable) |
| Payments recorded | 103,886 |
| Total of all payments | 16,008,872.12 |
| Without cancelled and unavailable orders | 15,739,137.01 |
| Sellers with revenue | 3,053 |
| Highest revenue for one seller | 229,237.63 from 1,155 items |

| Country | Orders | | Category | Items sold |
|---|---|---|---|---|
| Germany | 41,754 | | Bed_Bath_Table | 11,115 |
| France | 12,848 | | Health_Beauty | 9,670 |
| Netherlands | 11,629 | | Sports_Leisure | 8,641 |
| Belgium | 5,464 | | Furniture_Decor | 8,334 |
| Austria | 5,043 | | Computers_Accessories | 7,827 |

| Payment type | Payments | Share of payments | Share of value |
|---|---|---|---|
| credit_card | 76,795 | 73.92% | 78.34% |
| debit_card | 19,784 | 19.04% | 17.92% |
| voucher | 5,775 | 5.56% | 2.37% |
| prepaid_card | 1,529 | 1.47% | 1.36% |
| not_defined | 3 | 0.00% | 0.00% |

The customer file has 3,286 rows with no customer ID. They are skipped and counted. No rows in the five files are malformed.

### Timings

Median of five runs on an Intel Core i5-8265U with 8 GB of RAM, Windows 11, g++ 13.2.0, `-O2`.

| Step | Milliseconds |
|---|---|
| Load all five files | 908 |
| Orders by status | 3 |
| Orders by month | 7 |
| Orders by country | 3 |
| Orders by city | 4 |
| Payment summary | 10 |
| Seller ranking | 22 |
| Product categories | 26 |
| Finding all 99,441 customers and their orders | 51 |

These exclude printing. Peak memory after loading is about 141 MB.

## Build and run

You need a C++17 compiler. From the project folder:

```
g++ -std=c++17 -O2 -Wall -Wextra src/*.cpp -o fecom
```

On Windows with MinGW or MSYS2, add `-static` so that the program runs without the compiler's DLLs on the PATH. Then give it the folder that holds the data:

```
./fecom path/to/data
```

Without an argument it looks in the current folder.

### Getting the data

The data is not included in this repository.

1. Download [Fecom Inc. (e-Com Marketplace Orders Data)](https://www.kaggle.com/datasets/cemeraan/fecom-inc-e-com-marketplace-orders-data-crm) from Kaggle.
2. Unzip it into a folder.
3. Check that the folder holds these files: `Fecom Inc Customer List.csv`, `Fecom Inc Orders.csv`, `Fecom Inc Order Payments.csv`, `Fecom Inc Order Items.csv` and `Fecom Inc Products.csv`.

### Trying it without the download

`tests/sample` holds a small made-up data set:

```
./fecom tests/sample
```

Choosing 1 and entering `cust-1` prints:

```
Customer ID   : cust-1
Subscriber ID : sub-1
City          : Northport
Country       : Testland

Order ord-1
  status delivered, purchased 2024-01-05 10:00, delivered 2024-01-09 15:00
  payment 1: credit_card, 3 installment(s), 100.10
  payment 2: voucher, 1 installment(s), 0.20

Order ord-2
  status shipped, purchased 2024-02-01 12:00, delivered -
  payment 1: debit_card, 1 installment(s), 50.00

Orders: 2
```

## Tests

With Python 3 and `g++` on the PATH:

```
python tests/run_tests.py
```

This builds the program and runs three checks:

- Unit tests for the four structures, the CSV reader and the money parser.
- A leak check that counts calls to `new` and `delete` while loading data and visiting every menu, and fails if any allocation is left.
- End-to-end tests that drive the menus on the sample data, including invalid input, end of input, a very long ID and missing files.

The leak check was also run on the full dataset: 3,889,886 allocations, none left unfreed. It detects leaks only; it is not a substitute for a tool such as AddressSanitizer or Valgrind.

To repeat the comparison and timings on the full data:

```
python tools/crosscheck.py path/to/data
```

## Project structure

```
src/
  containers/           dynamic array, linked list, hash table, merge sort
  csv.*, money.h        parsing
  file_reader.*         loads the five files into the store
  structs.h             records and indexes
  order_analysis.cpp    orders by status, month, country and city
  payment_analysis.cpp  totals and payment types
  seller_ranking.cpp    revenue per seller
  category_analysis.cpp items per category
  menu.*, main.cpp      command-line interface
tests/                  unit tests, leak check, end-to-end tests, sample data
tools/                  Python comparison, timings and chart
docs/                   chart
```

## Limitations

- Everything is loaded into memory, and nothing is saved between runs.
- Customer lookup needs the exact ID.
- Cities are grouped by name, so two cities with the same name in different countries would be merged. This does not happen in this dataset.
- The reader expects these five file names and the column names used in the dataset.
- A quote that is never closed makes the rest of that file one bad row.
- Built and tested on Windows only.

## Data and licence

The data is [Fecom Inc. (e-Com Marketplace Orders Data)](https://www.kaggle.com/datasets/cemeraan/fecom-inc-e-com-marketplace-orders-data-crm) by Cem Eragan, licensed [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/). The results and chart above are summaries made from it and are shared under the same licence.

The publisher describes Fecom Inc. as a fictional company. The data nevertheless appears to be adapted from the [Brazilian E-Commerce Public Dataset by Olist](https://www.kaggle.com/datasets/olistbr/brazilian-ecommerce), which Olist describes as real, anonymised data. Both have 99,441 orders and 103,886 payments, the orders divide into the same numbers for each status, and two order IDs from this dataset appear in public code that works with Olist's. The files themselves have not been compared. Olist's dataset is by Olist and is also licensed [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/).

## Course context

This began as a Data Structures and Algorithms project at FLAME University and was largely rewritten after grading.

## Credits

Built by Shanay Sheth.
