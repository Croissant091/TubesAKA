import csv

# cleaning dataset, - deskripsi - time_minutes

cols = ["Place_Id", "Place_Name", "Category", "City", "Price", "Rating", "Lat", "Long"]

def clean_text(val):
    return (val or "").replace(",", " ").replace("\r", " ").replace("\n", " ").strip()

kept = 0
skipped = 0

with open("data/tourism_with_id.csv", encoding="utf-8-sig", newline="") as fin, \
     open("data/destinations_clean.csv", "w", encoding="utf-8", newline="") as fout:
    reader = csv.DictReader(fin)
    writer = csv.DictWriter(fout, fieldnames=cols)
    writer.writeheader()

    for row in reader:
        lat_raw = (row.get("Lat") or "").strip()
        lon_raw = (row.get("Long") or "").strip()
        valid = bool(lat_raw and lon_raw)
        if valid:
            try:
                lat = float(lat_raw)
                lon = float(lon_raw)
                place_id = int(float((row.get("Place_Id") or "").strip()))
                price = int(float((row.get("Price") or "0").strip() or "0"))
                rating = float((row.get("Rating") or "0").strip() or "0")
            except ValueError:
                valid = False

        if valid:
            writer.writerow({
                "Place_Id": place_id,
                "Place_Name": clean_text(row.get("Place_Name")),
                "Category": clean_text(row.get("Category")),
                "City": clean_text(row.get("City")),
                "Price": price,
                "Rating": rating,
                "Lat": lat,
                "Long": lon,
            })
            kept += 1
        else:
            skipped += 1

print(f"Selesai: {kept} baris bersih disimpan, {skipped} baris dilewati.")