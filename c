"""DUN output-grid, HEAL summary and Manual Cutting Plan routines.

The report formulas and placement logic are carried over from the supplied source.
"""

import re


def configure(context):
    globals().update(context)

def prepare_heal_cutting_plan(all_heal_results):

    summary = {}

    for row in all_heal_results or []:

        heal_length = round(row["heal_length"])
        scheme = row["scheme"]

        if heal_length not in summary:
            summary[heal_length] = {
                "scheme": scheme,
                "correction": 0.0,
            }

        # Same-sheet shear correction
        if scheme == 2:
            if row["sh1_no"] == row["sh2_no"]:
                summary[heal_length]["correction"] += 0.5

        elif scheme == 4:
            if (
                row["sh1_no"] == row["sh3_no"]
                and row["sh2_no"] == row["sh4_no"]
            ):
                summary[heal_length]["correction"] += 1.0

    return [
        {
            "heal_length": length,
            "scheme": summary[length]["scheme"],
            "correction": summary[length]["correction"],
        }
        for length in sorted(summary)
    ]


def prepare_manual_cutting_segments(all_heal_results):

    segments = {}

    for result in all_heal_results or []:

        scheme = result["scheme"]
        heal_length = round(result["heal_length"])

        # Future matching support:
        # Add a matching_group field to the HEAL result when
        # odd-odd/even-even matching is introduced.
        matching_group = result.get(
            "matching_group",
            "Odd-Even"
        )

        key = (
            matching_group,
            scheme,
            heal_length
        )

        if key not in segments:
            segments[key] = []

        segments[key].append(result)

    ordered_segments = []

    for key in sorted(
        segments,
        key=lambda item: (
            item[1],
            item[2],
            item[0]
        )
    ):

        matching_group, scheme, heal_length = key

        ordered_segments.append({
            "matching_group": matching_group,
            "scheme": scheme,
            "heal_length": heal_length,
            "results": segments[key],
        })

    return ordered_segments


def generate_manual_cutting_plan(
    put,
    segments,
    basket_name
):

    current_row = 22

    # --------------------------------------------------------
    # SECTION TITLE
    # --------------------------------------------------------

    put(
        "W22",
        "Manual Cutting Plan for " + str(basket_name) + " Basket"
    )

    # --------------------------------------------------------
    # SEGMENT GENERATION
    # --------------------------------------------------------

    for segment in segments:

        scheme = segment["scheme"]
        heal_length = segment["heal_length"]
        results = segment["results"]

        # ----------------------------------------------------
        # COMMON MATCHING INFORMATION
        # ----------------------------------------------------

        matching_group = segment["matching_group"]

        # ----------------------------------------------------
        # SINGLE-SHEET PLAN
        # ----------------------------------------------------

        if scheme == 1:

            image_start = current_row + 2
            header_row = current_row + 6
            data_start = header_row + 2

            image_end = image_start + 3
            data_end = data_start + len(results) - 1

            put(
                "W" + str(header_row),
                "S. No"
            )
            put(
                "X" + str(header_row),
                "ROLLING LENGTH"
            )
            put(
                "AA" + str(header_row),
                "COMMON HEAL LENGTH FOR THAT GROUP OF SHEETS"
            )
            put(
                "AB" + str(header_row),
                "x"
            )
            put(
                "AC" + str(header_row),
                "SUM OF QUANTITIES IN THIS SEGMENT"
            )

            put("X" + str(header_row + 1), "A(<70 mm)")
            put("Y" + str(header_row + 1), "Sheet No")
            put("Z" + str(header_row + 1), "B")
            put("AC" + str(header_row + 1), "QTY")

            for index, result in enumerate(results):

                row = data_start + index

                put("W" + str(row), index + 1)

                put(
                    "X" + str(row),
                    f'=IF(ISODD(Y{row}),CONCAT("S+",0),'
                    f'CONCAT("S+",36))'
                )

                put("Y" + str(row), result["sh1_no"])
                put("Z" + str(row), result["sh1_length"])

                put("AC" + str(row), "=$F$6")

            current_row = data_end + 2

        # ----------------------------------------------------
        # TWO-SHEET PLAN
        # ----------------------------------------------------

        elif scheme == 2:

            image_start = current_row + 2
            header_row = current_row + 7
            data_start = header_row + 2

            image_end = image_start + 4
            data_end = data_start + len(results) - 1

            put("W" + str(header_row), "S. No")
            put("X" + str(header_row), "ROLLING LENGTH")
            put("AA" + str(header_row), heal_length)
            put("AB" + str(header_row), "x")

            put(
                "AC" + str(header_row),
                f"=SUM(AC{data_start}:AC{data_end})"
            )

            put("X" + str(header_row + 1), "A(<70 mm)")
            put("Y" + str(header_row + 1), "Sheet No")
            put("Z" + str(header_row + 1), "B")
            put("AA" + str(header_row + 1), "Sheet No")
            put("AB" + str(header_row + 1), "D")
            put("AC" + str(header_row + 1), "QTY")

            for index, result in enumerate(results):

                row = data_start + index

                put("W" + str(row), index + 1)

                put(
                    "X" + str(row),
                    f'=IF(ISODD(Y{row}),'
                    f'CONCAT("S+",0+$J$4),'
                    f'CONCAT("S+",36+$J$4))'
                )

                put("Y" + str(row), result["sh1_no"])

                put(
                    "Z" + str(row),
                    f'=$B$9+($D$5/2+(Y{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put("AA" + str(row), result["sh2_no"])

                put(
                    "AB" + str(row),
                    f'=$B$9+($D$5/2+(AA{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put(
                    "AC" + str(row),
                    f'=IF((Y{row}=AA{row}),$F$6/2,$F$6)'
                )

            current_row = data_end + 2

        # ----------------------------------------------------
        # THREE-SHEET PLAN
        # ----------------------------------------------------

        elif scheme == 3:

            image_start = current_row + 2
            header_row = current_row + 7
            data_start = header_row + 2

            image_end = image_start + 4
            data_end = data_start + len(results) - 1

            put("W" + str(header_row), "S. No")
            put("X" + str(header_row), "ROLLING LENGTH")
            put("AA" + str(header_row), heal_length)
            put("AC" + str(header_row), "x")

            put(
                "AE" + str(header_row),
                f"=SUM(AF{data_start}:AF{data_end})"
            )

            put("X" + str(header_row + 1), "A(<70 mm)")
            put("Y" + str(header_row + 1), "Sheet No")
            put("Z" + str(header_row + 1), "B")
            put("AA" + str(header_row + 1), "Sheet No")
            put("AB" + str(header_row + 1), "D")
            put("AC" + str(header_row + 1), "E(<25 mm)")
            put("AD" + str(header_row + 1), "Sheet No")
            put("AE" + str(header_row + 1), "F")
            put("AF" + str(header_row + 1), "QTY")

            for index, result in enumerate(results):

                row = data_start + index

                put("W" + str(row), index + 1)

                put(
                    "X" + str(row),
                    f'=IF(ISODD(Y{row}),'
                    f'CONCAT("S+",0+$J$4),'
                    f'CONCAT("S+",36+$J$4))'
                )

                put("Y" + str(row), result["sh1_no"])

                put(
                    "Z" + str(row),
                    f'=$B$9+($D$5/2+(Y{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put("AA" + str(row), result["sh2_no"])

                put(
                    "AB" + str(row),
                    f'=$B$9+($D$5/2+(AA{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put(
                    "AC" + str(row),
                    f'=IF(ISODD(AD{row}),'
                    f'CONCAT("S+",0+$J$4),'
                    f'CONCAT("S+",36+$J$4))'
                )

                put("AD" + str(row), result["sh3_no"])

                put(
                    "AE" + str(row),
                    f'=$B$9+($D$5/2+(AD{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put(
                    "AF" + str(row),
                    f'=IF((Y{row}=AA{row}),$F$6/2,$F$6)'
                )

            current_row = data_end + 2

        # ----------------------------------------------------
        # FOUR-SHEET PLAN
        # ----------------------------------------------------

        elif scheme == 4:

            image_start = current_row + 2
            header_row = current_row + 8
            data_start = header_row + 2

            image_end = image_start + 5
            data_end = data_start + len(results) - 1

            put("W" + str(header_row), "S. No")
            put("X" + str(header_row), "ROLLING LENGTH")
            put("AC" + str(header_row), heal_length)
            put("AE" + str(header_row), "x")

            put(
                "AG" + str(header_row),
                f"=SUM(AH{data_start}:AH{data_end})"
            )

            put("X" + str(header_row + 1), "A(<70 mm)")
            put("Y" + str(header_row + 1), "Sheet No")
            put("Z" + str(header_row + 1), "B")
            put("AA" + str(header_row + 1), "Sheet No")
            put("AB" + str(header_row + 1), "D")
            put("AC" + str(header_row + 1), "E(<25 mm)")
            put("AD" + str(header_row + 1), "Sheet No")
            put("AE" + str(header_row + 1), "F")
            put("AF" + str(header_row + 1), "Sheet No")
            put("AG" + str(header_row + 1), "H")
            put("AH" + str(header_row + 1), "QTY")

            for index, result in enumerate(results):

                row = data_start + index

                put("W" + str(row), index + 1)

                put(
                    "X" + str(row),
                    f'=IF(ISODD(Y{row}),'
                    f'CONCAT("S+",0+$J$4),'
                    f'CONCAT("S+",36+$J$4))'
                )

                put("Y" + str(row), result["sh1_no"])

                put(
                    "Z" + str(row),
                    f'=$B$9+($D$5/2+(Y{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put("AA" + str(row), result["sh2_no"])

                put(
                    "AB" + str(row),
                    f'=$B$9+($D$5/2+(AA{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put(
                    "AC" + str(row),
                    f'=IF(ISODD(AD{row}),'
                    f'CONCAT("S+",0+$J$4),'
                    f'CONCAT("S+",36+$J$4))'
                )

                put("AD" + str(row), result["sh3_no"])

                put(
                    "AE" + str(row),
                    f'=$B$9+($D$5/2+(AD{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put("AF" + str(row), result["sh4_no"])

                put(
                    "AG" + str(row),
                    f'=$B$9+($D$5/2+(AF{row}-1)*($F$4/2))*(($D$9-$B$9)/$F$9)'
                )

                put(
                    "AH" + str(row),
                    f'=IF((Y{row}=AA{row}),$F$6/2,$F$6)'
                )

            current_row = data_end + 2

        # ----------------------------------------------------
        # N-SHEET PLAN
        # ----------------------------------------------------

        elif scheme == "n":

            image_start = current_row + 2
            header_row = current_row + 7
            data_start = header_row + 1

            image_end = image_start + 4
            data_end = data_start + len(results) - 1

            put("W" + str(header_row), "S. No")
            put("X" + str(header_row), "ROLLING LENGTH (Radius)")
            put("Z" + str(header_row), "A(<70 mm)")
            put("AA" + str(header_row), "Sheet No")
            put("AB" + str(header_row), "B")
            put("AC" + str(header_row), "n")
            put("AD" + str(header_row), "QTY")

            for index, result in enumerate(results):

                row = data_start + index

                put("W" + str(row), index + 1)

                put("X" + str(row), heal_length)

                put(
                    "Z" + str(row),
                    f'=IF(ISODD(AA{row}),'
                    f'CONCAT("S+",0+$J$4),'
                    f'CONCAT("S+",36+$J$4))'
                )

                put("AA" + str(row), result["sh1_no"])

                put("AB" + str(row), result["sh1_length"])

                put("AC" + str(row), result.get("radius_sheet_count", ""))

                put(
                    "AD" + str(row),
                    f'=IF(AC{row}=0,0,$F$6/AC{row})'
                )

            current_row = data_end + 2

        else:
            raise ValueError(
                "Unsupported manual cutting plan scheme: "
                + str(scheme)
            )

        print(
            "Manual segment generated:",
            matching_group,
            "Scheme:",
            scheme,
            "HEAL Length:",
            heal_length,
            "Rows:",
            data_start,
            "-",
            data_end
        )

    return current_row


def build_output_grid(context):
    """Build the Calc report grid using calculated results from MAIN.py."""
    globals().update(context)
    # ========================================================
    # PREPARE FINAL OUTPUT GRID FOR CALC
    # ========================================================

    # Determine the required number of rows for dynamic sections.
    sheet_rows = max(len(odd_sheets), len(even_sheets))
    heal_rows = len(all_heal_results or [])

    last_row = max(
        24 + sheet_rows,
        24 + heal_rows,
        100
    )

    # Report uses columns A:AD (30 columns).
    output_data = [
        [""] * 34
        for _ in range(last_row)
    ]

    def put(cell_ref, value):
        match = re.match(r"([A-Z]+)(\d+)", cell_ref)

        if not match:
            raise ValueError(f"Invalid cell reference: {cell_ref}")

        col_letters = match.group(1)
        row_index = int(match.group(2)) - 1

        col_index = 0
        for char in col_letters:
            col_index = col_index * 26 + ord(char) - ord("A") + 1
        col_index -= 1

        ensure_output_rows(row_index + 1)

        output_data[row_index][col_index] = value

    def ensure_output_rows(required_row):

        while len(output_data) < required_row:
            output_data.append([""] * 34)

    def put_vertical(start_cell, values):
        """Write a list vertically, starting at the specified cell."""

        import re

        match = re.fullmatch(r"([A-Z]+)([0-9]+)", start_cell)

        if not match:
            raise ValueError(
                "Invalid starting cell: " + start_cell
            )

        column_letters, start_row = match.groups()
        start_row = int(start_row)

        for index, value in enumerate(values):
            put(
                column_letters + str(start_row + index),
                value
            )

    # ========================================================
    # PROJECT HEADER
    # ========================================================

    put("A1", SO)
    put("A2", Name)
    put("D2", DNo)

    # ========================================================
    # DATA INPUT SECTION
    # ========================================================

    put("A3", "DATA INPUT SECTION")

    # Row 4
    put("A4", "Coil Width")
    put("B4", cw)
    put("C4", "Coil Thick")
    put("D4", ct)
    put("E4", "Pair Ht")
    put("F4", params["hp"])

    # Row 5
    put("A5", "Und Ht")
    put("B5", hu)
    put("C5", "Notch Ht")
    put("D5", hn)
    put("E5", "Pitch")
    put("F5", p)

    # Row 6
    put("A6", "Basket Type")
    put("C6", BktType)
    put("E6", "Qty (Nos)")
    put("F6", qty)

    # Row 7
    put("A7", "Bottom Outer L")
    put("B7", lbo)
    put("C7", "Top Outer L")
    put("D7", lto)
    put("E7", "Outer Height")
    put("F7", ho)

    # Row 8
    put("A8", "Basket Frame Thickness")
    put("C8", tbf)
    put("D8", "Filling Tolerance")
    put("F8", params["tf"])

    # Calculated parameters
    put("A9", "Bottom L")
    put("B9", params["lb"])
    put("C9", "Top L")
    put("D9", params["lt"])
    put("E9", "Height")
    put("F9", params["h"])

    put("A10", "Tan θ")
    put("B10", round(params["incr"],2))
    put("C10", "SH Tol")
    put("D10", f"{base_sh_qty} ({sh_tol})")
    put("E10", "No. of Sheets")
    put("F10", params["shq"])

    # ========================================================
    # NOTCH WIDTH PARAMETERS
    # ========================================================

    iterations = matching_result["iterations"] if matching_result else 0

    updated_notch_width = wn + (2 * iterations)

    corrected_notch_width = (
        updated_notch_width
        + 0.0092857 * cw
        + 0.7142857
    )

    adjusted_notch_width = (
        matching_result["adjusted_wnc"]
        if matching_result else corrected_notch_width
    )
    
    # Notch-width information
    put("G4", "Notch Width")
    put("I4", updated_notch_width)

    put("G5", "Corrected Notch Width")
    put("I5", round(corrected_notch_width,1))

    put("G6", "Pitch Match Tol")
    put("I6", tol)

    put("G7", "Adjusted Notch Width")
    put("I7", round(adjusted_notch_width,1))

    # Production Und & Notch Heights
    put("G10", "U")
    put("H10", hu-0.2)
    put("I10", "N")
    put("J10", hn-0.2)

    put("J4", (updated_notch_width-18)/2)

    # ========================================================
    # LENGTH SUMMARY
    # ========================================================

    put("A12", "Filled Length")
    put(
        "B12",
        round(wastage_summary["total_sheet_length"])
        if wastage_summary is not None else ""
    )
    put("C12", "mm")

    put("A13", "Rolled Length")
    put(
        "B13",
        round(wastage_summary["total_heal_length"])
        if wastage_summary is not None else ""
    )
    put("C13", "mm")

    put("A14", "Wastage")
    put(
        "B14",
        round(wastage_summary["wastage_percentage"],1)
        if wastage_summary is not None else ""
    )
    put("C14", "%")

    # ========================================================
    # MATERIAL / WEIGHT SUMMARY
    # ========================================================

    # Coil thickness values
    coil_thicknesses = [ct - 0.04, ct - 0.02, ct]

    # Assumed stretch factors (to be replaced with actual SF later)
    stretch_factors = [1.1689, 1.1699, 1.1709]

    # Filled and rolled lengths
    filled_length = wastage_summary["total_sheet_length"]
    rolled_length = wastage_summary["total_heal_length"]

    # Calculate weights for each thickness
    filled_weights = []
    rolled_weights = []
    basket_weights = []

    for thickness, sf in zip(coil_thicknesses, stretch_factors):

        filled_weight = (
            filled_length * cw * thickness * sf * 7850
        ) / 1_000_000_000

        rolled_weight = (
            rolled_length * cw * thickness * sf * 7850
        ) / 1_000_000_000

        basket_weight = filled_weight + web

        filled_weights.append(filled_weight)
        rolled_weights.append(rolled_weight)
        basket_weights.append(basket_weight)

    # Coil thickness range
    put("E11", "Coil Thick Range (+0/-0.04)")
    put("G11", "Unit")
    put("H11", coil_thicknesses[0])
    put("I11", coil_thicknesses[1])
    put("J11", coil_thicknesses[2])

    # Stretch factor
    put("E12", "Stretch Factor")
    put("H12", stretch_factors[0])
    put("I12", stretch_factors[1])
    put("J12", stretch_factors[2])

    # Filled weight
    put("E13", "Filled Weight / Bkt")
    put("G13", "kg")
    put("H13", round(filled_weights[0], 1))
    put("I13", round(filled_weights[1], 1))
    put("J13", round(filled_weights[2], 1))

    # Rolled weight
    put("E14", "Rolled Weight / Bkt")
    put("G14", "kg")
    put("H14", round(rolled_weights[0], 1))
    put("I14", round(rolled_weights[1], 1))
    put("J14", round(rolled_weights[2], 1))

    # Empty basket frame weight
    put("E15", "Empty Bkt (Frame) Wt")
    put("G15", "kg")
    put("H15", web)
    put("I15", web)
    put("J15", web)

    # Total basket weight
    put("E16", "Bkt Weight")
    put("G16", "kg")
    put("H16", round(basket_weights[0], 1))
    put("I16", round(basket_weights[1], 1))
    put("J16", round(basket_weights[2], 1))

    # Engineering weight limits
    put("E17", "Engg Wt.")
    put("G17", "Min")
    put("H17", wmin)
    put("I17", "Max")
    put("J17", wmax)

    # Stretch factor and weight calculations are intentionally
    # left blank because their calculation formulas are not
    # defined in the current Python source.

    # ========================================================
    # GENERATED SHEETS
    # ========================================================

    put("A20", "SHEET GENERATION")

    put("A21", "ODD Group")
    put("E21", "EVEN Group")

    put("A22", "Odd No.")
    put("B22", "Sheet")
    put("C22", "Height")

    put("E22", "Even No.")
    put("F22", "Sheet")
    put("G22", "Height")

    # Dynamic odd-sheet columns
    put_vertical(
        "A23",
        [sheet[0] for sheet in odd_sheets]
    )

    put_vertical(
        "B23",
        [(sheet[2]) for sheet in odd_sheets]
    )

    put_vertical(
        "C23",
        [round(sheet[1],2) for sheet in odd_sheets]
    )

    # Dynamic even-sheet columns
    put_vertical(
        "E23",
        [sheet[0] for sheet in even_sheets]
    )

    put_vertical(
        "F23",
        [(sheet[2]) for sheet in even_sheets]
    )

    put_vertical(
        "G23",
        [round(sheet[1],2) for sheet in even_sheets]
    )

    # ========================================================
    # SHEET MATCH & HEAL SHEAR LENGTH CALCULATION
    # ========================================================

    put("K21", "SHEET MATCH & HEAL SHEAR LENGTH CALCULATION")

    put("K22", "Sheet 1 (SH1)")
    put("M22", "Sheet 2 (SH3)")
    put("O22", "Sheet 3 (SH3)")
    put("Q22", "Sheet 4 (SH4)")

    put("S22", "Shear Length")
    put("T22", "C Value")
    put("U22", "G Value")

    put("K23", "No.")
    put("L23", "Length")

    put("M23", "No.")
    put("N23", "Length")

    put("O23", "No.")
    put("P23", "Length")

    put("Q23", "No.")
    put("R23", "Length")

    # Dynamic HEAL calculation columns
    heal_rows_data = all_heal_results or []

    put_vertical(
        "K24",
        [row["sh1_no"] for row in heal_rows_data]
    )
    put_vertical(
        "L24",
        [(row["sh1_length"]) for row in heal_rows_data]
    )

    put_vertical(
        "M24",
        [row["sh2_no"] for row in heal_rows_data]
    )
    put_vertical(
        "N24",
        [(row["sh2_length"]) for row in heal_rows_data]
    )

    put_vertical(
        "O24",
        [row["sh3_no"] for row in heal_rows_data]
    )
    put_vertical(
        "P24",
        [(row["sh3_length"]) for row in heal_rows_data]
    )

    put_vertical(
        "Q24",
        [row["sh4_no"] for row in heal_rows_data]
    )
    put_vertical(
        "R24",
        [(row["sh4_length"]) for row in heal_rows_data]
    )

    put_vertical(
        "S24",
        [(row["heal_length"]) for row in heal_rows_data]
    )

    put_vertical(
        "T24",
        [(row["c_value"]) for row in heal_rows_data]
    )

    put_vertical(
        "U24",
        [(row["g_value"]) for row in heal_rows_data]
    )

    # ========================================================
    # HEAL CUTTING PLAN
    # ========================================================

    heal_plan_summary = prepare_heal_cutting_plan(
        all_heal_results
    )

    if len(heal_plan_summary) > 10:
        raise ValueError(
            "More than 10 distinct HEAL lengths found. "
            "The HEAL Cutting Plan section supports only 10 rows."
        )

    # --------------------------------------------------------
    # HEIGHT REFERENCES
    # --------------------------------------------------------

    put("W1", "Undulation Height")
    put("Y1", "=H10")

    put("AA1", "Notch Height")
    put("AC1", "=J10")

    # --------------------------------------------------------
    # SECTION TITLE
    # --------------------------------------------------------

    put(
        "W2",
        "HEAL Cutting Plan for " + str(Name) + " Basket"
    )

    # --------------------------------------------------------
    # COLUMN HEADINGS
    # --------------------------------------------------------

    put("W3", "S. No")
    put("X3", "SH Length")
    put("Y3", "Sheets/Rolled SH")
    put("Z3", "Nos")
    put("AA3", "Correction for Same Sheet Shear")
    put("AB3", "Corrected Nos")
    put("AC3", "Bkt Qty")
    put("AD3", "SH Qty")

    # --------------------------------------------------------
    # DISTINCT HEAL LENGTH DETAILS
    # --------------------------------------------------------

    for index in range(10):

        row_number = index + 4

        # Serial number
        put("W" + str(row_number), index + 1)

        if index < len(heal_plan_summary):

            item = heal_plan_summary[index]

            # Distinct HEAL length
            put(
                "X" + str(row_number),
                item["heal_length"]
            )

            # Total sheets planned at this HEAL length
            put(
                "Y" + str(row_number),
                item["scheme"]
            )

            # Same-sheet shear correction
            put(
                "AA" + str(row_number),
                item["correction"]
            )

        # Number of HEAL cutting plans at this length
        put(
            "Z" + str(row_number),
            (
                f'=COUNTIFS($S$24:$S$200;">"&X{row_number}-1;'
                f'$S$24:$S$200;"<"&X{row_number}+1)'
            )
        )

        # Corrected number of HEAL cutting plans
        put(
            "AB" + str(row_number),
            f"=Z{row_number}-AA{row_number}"
        )

        # Basket quantity
        put(
            "AC" + str(row_number),
            "=$F$6"
        )

        # Total HEAL sheet quantity
        put(
            "AD" + str(row_number),
            f"=AB{row_number}*AC{row_number}"
        )

    # --------------------------------------------------------
    # CHECK ROW
    # --------------------------------------------------------

    put("Z14", "CHECK")
    put("AA14", "Sheets / Bkt")

    check_formula = "=" + "+".join(
        f"Y{i}*AB{i}" for i in range(4, 14)
    )

    put("AB14", "=Y4*AB4+Y5*AB5+Y6*AB6+Y7*AB7+Y8*AB8+Y9*AB9+Y10*AB10+Y11*AB11+Y12*AB12+Y13*AB13")

    # --------------------------------------------------------
    # WEIGHT SUMMARY
    # --------------------------------------------------------

    put("W15", "Coil Thickness, mm")
    put("AA15", "=H11")
    put("AB15", "=I11")
    put("AC15", "=J11")

    put("W16", "Expected Basket Weight, kg")
    put("AA16", "=H16")
    put("AB16", "=I16")
    put("AC16", "=J16")

    put("W17", "Engg Design Annexure Weight Range, kg")
    put("AA17", "=H17")
    put("AB17", "=J17")

    # ========================================================
    # MANUAL CUTTING PLAN
    # ========================================================

    manual_segments = prepare_manual_cutting_segments(
        all_heal_results
    )
 
    manual_plan_end_row = generate_manual_cutting_plan(
        put,
        manual_segments,
        Name
    )

    print(
        "\nManual Cutting Plan completed.",
        "Total independent segments:",
        len(manual_segments)
    )


    return output_data