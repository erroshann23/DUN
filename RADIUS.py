"""Radius basket sheet and HEAL calculations.

This module implements the agreed Radius equations independently. It is not
wired into MAIN.py yet; combined-basket orchestration is the next integration step.
"""

import math


def calculate_radius_parameters(inputs, last_sheet_no, taper_params):
    """Calculate Radius dimensions and the first Radius sheet number."""
    lro = float(inputs["lro"])
    hro = float(inputs["hro"])
    tbf = float(inputs["tbf"])
    tf = float(taper_params["tf"])
    ho = float(inputs["ho"])
    hn = float(inputs["hn"])
    hp = float(taper_params["hp"])

    lr = lro - (2 * tbf) - tf
    hr = hro - ho - tbf
    if hr <= 0 or hp <= 0:
        raise ValueError("Radius height and pair height must be positive.")

    radius_sheet_qty = math.floor((hr - hn / 2) / hp) * 2
    if radius_sheet_qty < 0:
        raise ValueError("Calculated Radius sheet quantity is negative.")

    return {
        "lr": lr,
        "hr": hr,
        "radius_sheet_qty": radius_sheet_qty,
        "tan_beta": lr / hr,
        "start_sheet_no": int(last_sheet_no) + 1,
        "hn": hn,
        "hp": hp,
        "pitch": float(inputs["p"]),
    }


def generate_radius_sheets(params):
    """Generate all Radius sheets, retaining odd/even grouping metadata."""
    sheets = []
    start_no = params["start_sheet_no"]
    pitch = params["pitch"]
    if pitch <= 0:
        raise ValueError("Notch pitch must be positive for Radius sheet adjustment.")

    for offset in range(params["radius_sheet_qty"]):
        sheet_no = start_no + offset
        height = params["hn"] / 2 + offset * params["hp"] / 2
        theoretical_length = params["lr"] - params["tan_beta"] * height
        adjusted_pitch_count = round(theoretical_length / pitch)
        adjusted_length = adjusted_pitch_count * pitch
        sheets.append({
            "sheet_no": sheet_no,
            "height": height,
            "theoretical_length": theoretical_length,
            "adjusted_pitch_count": adjusted_pitch_count,
            "adjusted_length": adjusted_length,
            "diff": theoretical_length - adjusted_length,
            "group": "Odd" if sheet_no % 2 else "Even",
        })
    return sheets


def calculate_radius_heal_rows(radius_sheets, basket_qty, max_shear_length=1800):
    """Create Radius HEAL rows with an even N dividing basket quantity."""
    basket_qty = int(basket_qty)
    if basket_qty <= 0:
        raise ValueError("Basket quantity must be a positive integer.")

    rows = []
    for sheet in radius_sheets:
        sheet_length = sheet["adjusted_length"]
        if sheet_length <= 0:
            raise ValueError(
                "Radius adjusted sheet length must be positive; "
                "check Radius dimensions and pitch adjustment."
            )

        n = int(max_shear_length // sheet_length)
        if n % 2:
            n -= 1
        while n >= 2 and basket_qty % n != 0:
            n -= 2
        if n < 2:
            raise ValueError(
                "No valid even Radius HEAL sheet quantity divides Basket Quantity "
                f"for sheet {sheet['sheet_no']} (length={sheet_length})."
            )

        rows.append({
            "sheet_no": sheet["sheet_no"],
            "sheet_length": sheet_length,
            "n": n,
            "qty_per_heal": basket_qty // n,
            "heal_length": 70 + sheet_length * n,
            "type": "Radius",
        })
    return rows


def prepare_radius_heal_cutting_plan(radius_heal_rows):
    """Summarize Radius-only HEAL lengths, quantities and correction terms.

    Each row may optionally contain ``sheet_counts``: the individual counts of
    Radius sheets grouped into that HEAL length. The correction is sum((n-1)/n).
    """
    summary = {}
    for item in radius_heal_rows:
        length = round(item["heal_length"])
        entry = summary.setdefault(length, {"total_sheets": 0, "correction": 0.0})
        counts = item.get("sheet_counts", [item.get("n", 0)])
        for n in counts:
            if n <= 0:
                raise ValueError("Radius sheet count for correction must be positive.")
            entry["total_sheets"] += n
            entry["correction"] += (n - 1) / n

    result = []
    for length in sorted(summary):
        item = summary[length]
        total = item["total_sheets"]
        correction = item["correction"]
        corrected_count = total / (total - correction) if total != correction else 0
        result.append({
            "heal_length": length,
            "total_sheets": total,
            "correction": correction,
            "corrected_count": corrected_count,
            "type": "Radius",
        })
    return result