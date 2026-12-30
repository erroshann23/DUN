"""Entry point for the DUN cutting-plan program.

Reads Calc inputs, orchestrates the calculation modules and writes output.csv.
"""

import csv
from pathlib import Path
import TAPER_SQUARE
import DUN_CUTTING_PLAN

BASE_DIR = Path(__file__).resolve().parent
INPUT_CSV = BASE_DIR / "input.csv"
OUTPUT_CSV = BASE_DIR / "output.csv"

def load_inputs_from_csv():
    """Read key-value inputs exported from LibreOffice Calc."""

    if not INPUT_CSV.exists():
        raise FileNotFoundError(
            "Input file not found: " + str(INPUT_CSV)
        )

    inputs = {}

    with INPUT_CSV.open(
        "r",
        newline="",
        encoding="utf-8-sig"
    ) as csv_file:

        reader = csv.reader(csv_file)

        for row_number, row in enumerate(reader, start=1):

            #print(f"Row {row_number}: {row!r}")

            if not row:
                continue

            if len(row) < 2:
                #print("WARNING: Column B is missing!")
                continue

            key = row[0].strip()
            value = row[1].strip()

            inputs[key] = value

    return inputs


def write_output_csv(output_data):
    """Write a cell-positioned report grid to output.csv."""

    with OUTPUT_CSV.open(
        "w",
        newline="",
        encoding="utf-8"
    ) as csv_file:

        writer = csv.writer(csv_file)
        writer.writerows(output_data)

    print("\n"+"Output CSV successfully generated:", OUTPUT_CSV)


def apply_csv_inputs():

    inputs = load_inputs_from_csv()

    # Map CSV column A names to Python variable names
    field_mapping = {
        "Name": "Basket Name",
        "SO": "SO",
        "BktType": "BktType",
        "DNo": "DNo",
        "cw": "cw",
        "ct": "ct",
        "hu": "hu",
        "hn": "hn",
        "p": "p",
        "qty": "qty",
        "base_sh_qty": "base_sh_qty",
        "sh_tol": "sh_tol",
        "wn": "wn",
        "tol": "tol",
        "web": "web",
        "tbf": "tbf",
        "wmin": "wmin",
        "wmax": "wmax",
        "lbo": "lbo",
        "lto": "lto",
        "ho": "ho"
    }

    integer_fields = [
        "qty", "base_sh_qty"
    ]

    float_fields = [
        "cw", "ct", "hu", "hn", "p",
        "wn", "tol", "web", "tbf", "wmin", "wmax",
        "lbo", "lto", "ho"
    ]

    for variable, csv_field in field_mapping.items():

        if csv_field not in inputs:
            raise ValueError(
                "Missing CSV field: " + csv_field
            )

        value = inputs[csv_field]

        if variable in integer_fields:
            globals()[variable] = int(float(value))

        elif variable in float_fields:
            globals()[variable] = float(value)

        else:
            globals()[variable] = value

    # Retrieve assigned values
    base_sh_qty = globals()["base_sh_qty"]
    sh_tol = globals()["sh_tol"].strip()

    # Validate sheet quantity tolerance
    tolerance_options = [
        "-3/+3", "-3/+2", "-3/+1", "-3/+0",
        "-2/+3", "-2/+2", "-2/+1", "-2/+0",
        "-1/+3", "-1/+2", "-1/+1", "-1/+0",
        "0/+3", "0/+2", "0/+1", "0/+0"
    ]

    if sh_tol not in tolerance_options:
        raise ValueError(
            "Invalid sheet quantity tolerance: " + sh_tol
        )

    # Calculate minimum and maximum sheet quantities
    lower_tol, upper_tol = sh_tol.split("/")

    min_sh_qty = base_sh_qty + int(lower_tol)
    max_sh_qty = base_sh_qty + int(upper_tol)

    if min_sh_qty < 1 or max_sh_qty < min_sh_qty:
        raise ValueError(
            "Invalid sheet quantity limits. "
            "Check Base Sheet Quantity and Sheet Quantity Tolerance."
        )

    # Keep calculated values available to the existing program
    globals()["min_sh_qty"] = min_sh_qty
    globals()["max_sh_qty"] = max_sh_qty

    print("\nAll inputs are assigned successfully.")
    print("Base Sheet Quantity :", base_sh_qty)
    print("Sheet Quantity Tol. :", sh_tol)
    print("Minimum Sheet Qty   :", min_sh_qty)
    print("Maximum Sheet Qty   :", max_sh_qty)


def main():
    print("\nLoading inputs from Calc...")
    apply_csv_inputs()

    context = {
        key: value for key, value in globals().copy().items()
        if key in {
            "Name", "SO", "BktType", "DNo", "cw", "ct", "hu", "hn", "p",
            "qty", "base_sh_qty", "sh_tol", "wn", "tol", "web", "tbf",
            "wmin", "wmax", "lbo", "lto", "ho", "min_sh_qty", "max_sh_qty",
            "group_size", "max_shear_length", "WEIGHT_DIFF_LIMIT",
            "HEIGHT_ADJUSTMENT_STEP", "MAX_ADJUSTMENT_STEPS"
        }
    }

    TAPER_SQUARE.configure(context)

    # Existing Tapered/Square calculation sequence retained.
    params = TAPER_SQUARE.calculate_parameters()
    params = TAPER_SQUARE.adjust_sheet_quantity(params)
    context["hu"] = params["hu"]
    context["hn"] = params["hn"]
    TAPER_SQUARE.configure(context)
    params = TAPER_SQUARE.calculate_parameters()

    TAPER_SQUARE.display_inputs(params)
    odd_sheets, even_sheets = TAPER_SQUARE.generate_sheets(params)
    TAPER_SQUARE.display_sheets(odd_sheets, even_sheets)

    matching_result = TAPER_SQUARE.run_matching(odd_sheets, even_sheets, params)
    all_heal_results = (
        matching_result["heal_results"] if matching_result is not None else None
    )
    wastage_summary = None
    if all_heal_results is not None:
        wastage_summary = TAPER_SQUARE.calculate_wastage_percentage(
            odd_sheets, even_sheets, all_heal_results
        )

    report_context = dict(context)
    report_context.update({
        "params": params,
        "odd_sheets": odd_sheets,
        "even_sheets": even_sheets,
        "matching_result": matching_result,
        "all_heal_results": all_heal_results,
        "wastage_summary": wastage_summary,
    })
    DUN_CUTTING_PLAN.configure(report_context)
    output_data = DUN_CUTTING_PLAN.build_output_grid(report_context)
    write_output_csv(output_data)


if __name__ == "__main__":
    main()