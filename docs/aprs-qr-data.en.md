# APRS station data as a QR code ("APRS data")

[Español](aprs-qr-data.md) · **English**

For anyone who wants to write an application that reads the QR code of an APRS station shown by **Peperina** (Baofeng DM-32 / DM-32UV). It is the third page of the QR screen opened with the **menu key** from the page of a station heard (the one that opens by itself when a beacon arrives on an analogue APRS channel, or from **Last heard**).

![The APRS data screen on the radio](aprs-qr-data.png)

## The pages of the QR screen

| Page | Contents | When |
|---|---|---|
| 1/3 | `geo:` + latitude,longitude (Android maps: OsmAnd, Organic Maps…) | The station has a position |
| 2/3 | `https://maps.apple.com/?q=` + latitude,longitude (Apple Maps) | The station has a position |
| 3/3 (or 1/1) | JSON with the station's data (this document) | Always |

- With a position there are three pages, and the data are on **3/3**.
- Without one there is only the data page, **1/1** (no page arrows).
- ◀ ▶ (or ▲ ▼, or the knob) change page. The back key (red) closes the screen; it doesn't close by itself.

## What the QR code holds

Plain **UTF-8** text, one **JSON** object (RFC 8259), in a standard QR code (byte mode, error correction **M**, versions 1 to 6, up to **106 bytes**). There is no URL prefix or scheme: the text starts directly with `{"call":"`.

```json
{"call":"LU1ABC-9","lat":-34.60370,"lon":-58.38160,"alt":376,"cmt":"Test comment"}
```

| Key | Type | Present | Meaning |
|---|---|---|---|
| `call` | string | Always | Callsign of the station heard (the source of the APRS packet, with its SSID if it has one, e.g. `LU1ABC-9`) |
| `lat` | number | Only if the station sent a position | Latitude in decimal degrees, positive north, 5 decimals (about 1 m) |
| `lon` | number | Only if the station sent a position | Longitude in decimal degrees, positive east, 5 decimals |
| `alt` | number (integer) | Only if the APRS packet has an altitude | Altitude in **metres** above mean sea level, rounded; decoded from the APRS altitude in feet (`/A=...`, Mic-E `xxx}`, compressed position) |
| `cmt` | string | Only if the station sent a comment or status | APRS comment / status, without the `/A=...` altitude extension; JSON's special characters are escaped (`\"`, `\\`, `\u00XX`) |

- Missing keys **are left out**; no `null` or empty values are sent.
- `lat`, `lon` and `alt` are JSON numbers, **not** strings.
- The keys come in the table's order, but an application must not rely on it.
- Ignore unknown keys that may be added later (compatibility).
- `call` and `cmt` can come from any station heard over the air: treat them as **untrusted** text (validate it, and escape it if you show it in HTML or store it in a database). Validate `lat`/`lon`/`alt` too (`lat` from -90 to 90, `lon` from -180 to 180, a reasonable `alt`).

### Examples

A station with position, altitude and comment:

```json
{"call":"LU1ABC-9","lat":-34.60370,"lon":-58.38160,"alt":376,"cmt":"Test comment"}
```

Without altitude (`alt` isn't sent):

```json
{"call":"LU1ABC-9","lat":-34.60370,"lon":-58.38160,"cmt":"On the way"}
```

Without a position (there is only the data page):

```json
{"call":"LU2XYZ","cmt":"Fixed station"}
```

Without a comment:

```json
{"call":"LU1ABC-9","lat":-34.60370,"lon":-58.38160}
```

### Size limit and trimming

- The whole JSON can't be longer than **106 bytes** (the limit of a version 6 QR code with correction M).
- The station's stored comment takes up to **31 bytes**. If the escaped JSON doesn't fit in 106 bytes, `cmt` is cut at a valid UTF-8 character boundary (it never leaves invalid JSON or splits a multibyte character). The scanned comment can therefore be shorter than the original.
- `call`, `lat`, `lon` and `alt` are never cut; they always fit.

### Reading it in the application

Any QR reader returns the text as it is; the codes of pages 1 and 2 need no parsing (they are links for the browser or maps). On the data page the text is always a valid JSON object. In Python:

```python
import json

def read_aprs_data(qr_text):
    d = json.loads(qr_text)
    call = d.get("call")
    if not isinstance(call, str) or not call:
        raise ValueError("no APRS station in this QR code")
    lat = d.get("lat")
    lon = d.get("lon")
    alt = d.get("alt")
    cmt = d.get("cmt", "")
    # lat/lon/alt may be missing; check types and ranges before using them
    return {"call": call, "lat": lat, "lon": lon, "alt": alt, "cmt": cmt}
```

To tell the data code from the map ones when scanning any page: pages 1 and 2 start with `geo:` or `https://maps.apple.com/`; the data page starts with `{` and has the key `call`.

## Trying it on the radio

1. Update with the **Peperina 0.12.8 r2** package (or later).
2. Go to an analogue APRS channel (for example 144.390) or open an APRS station in **Last heard**.
3. On the station's page, press the **menu key** (≡ QR).
4. Go to the **APRS data** page (◀ ▶) and scan the code with the test application.

The text of a data page read from the radio (its comment is in Spanish):

```
{"call":"LU1ABC-9","lat":-34.60370,"lon":-58.38160,"alt":376,"cmt":"Comentario de prueba"}
```
