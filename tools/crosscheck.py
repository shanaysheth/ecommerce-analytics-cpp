"""Compares every result on a data folder with a separate Python calculation,
reports load and query times, and draws the orders-per-month chart.

Usage: python tools/crosscheck.py DATA_FOLDER [--runs N] [--chart FILE.svg]
"""
import argparse
import collections
import csv
import os
import re
import statistics
import subprocess
import sys
from decimal import Decimal
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NOT_SOLD = {"canceled", "unavailable"}


def build():
    (ROOT / "build").mkdir(exist_ok=True)
    exe = ROOT / "build" / ("report.exe" if os.name == "nt" else "report")
    sources = [str(p) for p in (ROOT / "src").glob("*.cpp") if p.name != "main.cpp"]
    command = [os.environ.get("CXX", "g++"), "-std=c++17", "-O2", "-I", str(ROOT / "src"),
               str(ROOT / "tools" / "report.cpp"), *sources, "-o", str(exe)]
    if os.name == "nt":
        command.append("-static")
    subprocess.run(command, check=True)
    return exe


def read(folder, name):
    with open(folder / f"Fecom Inc {name}.csv", encoding="utf-8-sig", newline="") as f:
        first = f.readline()
        f.seek(0)
        rows = csv.DictReader(f, delimiter=";" if ";" in first else ",")
        # Leave out the rows the program reports as bad: wrong width or a bad amount.
        return [r for r in rows if None not in r and None not in r.values()
                and is_amount(r.get("Payment_Value", "0"))]


def is_amount(text):
    return re.fullmatch(r"\d+(\.\d{1,2})?", text) is not None


def expected(folder):
    """The same results worked out independently, as {kind: rows}."""
    customers = {r["Customer_Trx_ID"]: r for r in read(folder, "Customer List")
                 if r["Customer_Trx_ID"]}
    orders = {r["Order_ID"]: r for r in read(folder, "Orders")}
    payments = read(folder, "Order Payments")
    items = read(folder, "Order Items")
    category = {r["Product_ID"]: r["Product_Category_Name"] or "Unknown"
                for r in read(folder, "Products")}

    def largest_first(counter):
        return sorted(([k, str(v)] for k, v in counter.items()), key=lambda r: (-int(r[1]), r[0]))

    def by_name(counter):
        return sorted([k, str(v)] for k, v in counter.items())

    def sold(order_id):
        return order_id not in orders or orders[order_id]["Order_Status"] not in NOT_SOLD

    out = {}
    rows = orders.values()
    out["status"] = by_name(collections.Counter(r["Order_Status"] for r in rows))
    out["month"] = by_name(collections.Counter(r["Order_Purchase_Timestamp"][:7] for r in rows))
    for kind, column in (("country", "Customer_Country"), ("city", "Customer_City")):
        out[kind] = largest_first(collections.Counter(
            customers[r["Customer_Trx_ID"]][column]
            for r in rows if r["Customer_Trx_ID"] in customers))
    out["category"] = largest_first(collections.Counter(
        category.get(i["Product_ID"], "Unknown") for i in items))

    types = collections.defaultdict(lambda: [0, Decimal(0)])
    paid = collections.defaultdict(lambda: [0, Decimal(0)])
    for p in payments:
        value = Decimal(p["Payment_Value"])
        for bucket in (types[p["Payment_Type"]], paid[p["Order_ID"]]):
            bucket[0] += 1
            bucket[1] += value
    out["type"] = [[k, str(n), f"{v:.2f}"] for k, (n, v) in sorted(types.items())]
    total = sum(Decimal(p["Payment_Value"]) for p in payments)
    fulfilled = sum(Decimal(p["Payment_Value"]) for p in payments if sold(p["Order_ID"]))
    out["total"] = [["all", str(len(payments)), f"{total:.2f}"], ["fulfilled", "0", f"{fulfilled:.2f}"]]

    sellers = collections.defaultdict(lambda: [0, Decimal(0)])
    for i in items:
        if sold(i["Order_ID"]):
            sellers[i["Seller_ID"]][0] += 1
            sellers[i["Seller_ID"]][1] += Decimal(i["Price"])
    out["seller"] = [[k, str(n), f"{v:.2f}"] for k, (n, v) in
                     sorted(sellers.items(), key=lambda kv: (-kv[1][1], kv[0]))]

    out["order"] = [[k, r["Customer_Trx_ID"], r["Order_Status"], r["Order_Purchase_Timestamp"],
                     r["Order_Delivered_Customer_Date"], str(paid[k][0] if k in paid else 0),
                     f"{paid[k][1] if k in paid else 0:.2f}"] for k, r in orders.items()]
    with_orders = sum(1 for r in rows if r["Customer_Trx_ID"] in customers)
    out["lookups"] = [[str(len(customers)), str(with_orders)]]
    return out


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("data", type=Path)
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--chart", type=Path)
    args = parser.parse_args()

    exe = build()
    times = collections.defaultdict(list)
    for _ in range(args.runs):
        result = subprocess.run([str(exe), str(args.data)], capture_output=True, check=True)
        got = collections.defaultdict(list)
        for line in result.stdout.decode("utf-8").splitlines():
            kind, *fields = line.split("\t")
            if kind == "time":
                times[fields[0]].append(float(fields[1]))
            else:
                got[kind].append(fields)

    want = expected(args.data)
    different = 0
    for kind, rows in want.items():
        same = got[kind] == rows
        different += not same
        print(f"{kind:9} {len(rows):7} rows  {'match' if same else 'DIFFERENT'}")
        if not same:
            bad = [(a, b) for a, b in zip(got[kind], rows) if a != b]
            print("   C++ rows:", len(got[kind]), "first differences:", bad[:3])

    print("\nfiles (loaded, skipped, bad)")
    for row in got["file"]:
        print("  ", *row)
    print("hash tables (name, keys, buckets, longest chain)")
    for row in got["table"]:
        print("  ", *row)
    print(f"\ntimes in ms, median (min-max) of {args.runs} runs")
    for name, values in times.items():
        print(f"  {name:22} {statistics.median(values):9.2f} ({min(values):.2f}-{max(values):.2f})")
    print("\ntotals:", got["total"])
    for kind, limit in (("status", 9), ("country", 5), ("city", 5), ("category", 5), ("type", 9)):
        print(kind, got[kind][:limit])
    print("month", got["month"])
    print("top seller revenues", [r[1:] for r in got["seller"][:3]], "sellers ranked", len(got["seller"]))

    if args.chart:
        write_chart(args.chart, [(k, int(v)) for k, v in got["month"]])
    sys.exit(1 if different else 0)


def write_chart(path, months):
    """A plain bar chart as SVG, so that no plotting library is needed."""
    counts = dict(months)
    year, month = map(int, months[0][0].split("-"))
    months = []
    while not months or months[-1][0] < max(counts):  # months with no orders get an empty slot
        name = f"{year:04}-{month:02}"
        months.append((name, counts.get(name, 0)))
        year, month = (year + 1, 1) if month == 12 else (year, month + 1)
    width, height, left, top, bottom = 860, 380, 60, 56, 70
    plot_w, plot_h = width - left - 16, height - top - bottom
    step = plot_w / len(months)
    ceiling = (max(v for _, v in months) // 2000 + 1) * 2000
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
             f'viewBox="0 0 {width} {height}" font-family="sans-serif" font-size="12">',
             f'<rect width="{width}" height="{height}" fill="#ffffff"/>',
             f'<text x="{left}" y="24" font-size="16" fill="#1f2328">Orders per month</text>',
             f'<text x="{left}" y="42" fill="#59636e">All order statuses, by purchase date. '
             'The first and last months have very few orders.</text>']
    for tick in range(0, ceiling + 1, 2000):
        y = top + plot_h - plot_h * tick / ceiling
        parts.append(f'<line x1="{left}" x2="{width - 16}" y1="{y:.1f}" y2="{y:.1f}" stroke="#d1d9e0"/>')
        parts.append(f'<text x="{left - 8}" y="{y + 4:.1f}" text-anchor="end" fill="#59636e">{tick:,}</text>')
    for i, (month, value) in enumerate(months):
        x = left + i * step
        bar = plot_h * value / ceiling
        parts.append(f'<rect x="{x + 3:.1f}" y="{top + plot_h - bar:.1f}" width="{step - 6:.1f}" '
                     f'height="{bar:.1f}" fill="#2a78d6"><title>{month}: {value:,}</title></rect>')
        cx, cy = x + step / 2 + 4, top + plot_h + 12
        parts.append(f'<text x="{cx:.1f}" y="{cy}" transform="rotate(-55 {cx:.1f} {cy})" '
                     f'text-anchor="end" fill="#59636e">{month}</text>')
    parts.append("</svg>")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(parts) + "\n", encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
