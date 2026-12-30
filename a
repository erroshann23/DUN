"""DUN cutting-plan calculations for Tapered and Square baskets.

This is a structural split of the supplied DUN_2ND_EDITION.py source.
The calculation routines are intentionally retained without algorithm changes.
"""

import math

# Values are supplied by MAIN.py through configure().

def configure(context):
    globals().update(context)

group_size = 10                  # Size of a Group During Single Sheet Plan
# HEAL Condition
max_shear_length = 1800          # Critical Length for HEAL Cutting
# SHEET QUANTITY / WEIGHT ADJUSTMENT SETTINGS
WEIGHT_DIFF_LIMIT = 2.0         # kg - configurable; set required limit
HEIGHT_ADJUSTMENT_STEP = 0.1     # mm
MAX_ADJUSTMENT_STEPS = 10000     # Safety limit against endless loops



def calculate_parameters(hu_value=None, hn_value=None):
# Filling Tolerance
    if cw >= 400:
        tf = 6
    else:
        tf = 3
    if hu_value is None:
        hu_value = hu

    if hn_value is None:
        hn_value = hn
    hp = hu_value + hn_value              # Pair Height
    lb = lbo - 2 * tbf - tf               # Bottom Length
    lt = lto - 2 * tbf - tf               # Top Length
    h = ho - 2 * tbf - 3                  # Height
    incr = (lt - lb) / h                  # Tanθ (Increment)
    shq = round(h / hp * 2)               # Sheet Quantity
    wnc = wn + 0.0092857 * cw + 0.7142857 # Corrected Notch Width

    return {"tf": tf,
        "hu": hu_value,
        "hn": hn_value,
	"hp": hp,
        "lb": lb,
        "lt": lt,
        "h": h,
        "incr": incr,
        "shq": shq,
        "wnc": wnc,
        "p": p,
        "tol": tol,
        "max_shear_length": max_shear_length,
        "qty": qty,
        "group_size": group_size,}


def display_inputs(params):
    print("=" * 60)
    print("                 DUN CUTTING PLAN")
    print("=" * 60)
    print("\n---------------- PROJECT DATA ----------------")
    print("Project Name           :", Name)
    print("SO Number              :", SO)
    print("Basket Type            :", BktType)
    print("Drawing Number         :", DNo)
    print("\n---------------- COIL DETAILS ----------------")
    print("Coil Width             :", cw, "mm")
    print("Coil Thickness         :", ct, "mm")
    print("\n---------------- PROFILE DETAILS -------------")
    print("Undulation Height      :", hu, "mm")
    print("Notch Height           :", hn, "mm")
    print("Notch Pitch            :", p, "mm")
    print("Notch Width            :", wn, "mm")
    print("\n-------------- BASKET DETAILS ---------------")
    print("Basket Quantity        :", qty)
    print("Bottom Outer Length    :", lbo, "mm")
    print("Top Outer Length       :", lto, "mm")
    print("Outer Height           :", ho, "mm")
    print("Frame Thickness        :", tbf, "mm")
    print("Filling Tolerance      :", params["tf"], "mm")
    print("\n--------------- HEAL CONDITIONS --------------")
    print("Critical HEAL Length   :", max_shear_length, "mm")
    print("\n-------- SINGLE SHEET GROUP DETAILS ----------")
    print("Single Sheet Group QTY :", group_size, "Nos")
    print("\n------------ CALCULATED PARAMETERS -----------")
    print("Pair Height            :", round(params["hp"], 2), "mm")
    print("Bottom Length          :", round(params["lb"], 2), "mm")
    print("Top Length             :", round(params["lt"], 2), "mm")
    print("Height                 :", round(params["h"], 2), "mm")
    print("Tanθ (Increment)       :", round(params["incr"], 2))
    print("Sheet Quantity         :", params["shq"], "Nos")
    print("Corrected Notch W.     :", round(params["wnc"], 1), "mm")
    print("Empty Basket Weight    :", web, "kg")
    print("Minimum Basket Weight  :", wmin, "kg")
    print("Maximum Basket Weight  :", wmax, "kg")
    print("Matching Tolerance     :", tol, "mm")


def generate_sheets(params):
    odd_sheets = []
    even_sheets = []

    for i in range(1, params["shq"] + 1):
        shloc = params["hn"] / 2 + (i - 1) * params["hp"] / 2
        shl = (params["lb"] + shloc * params["incr"])
        sheet = (i, shloc, shl)
        if i % 2 == 0:
            even_sheets.append(sheet)
        else:
            odd_sheets.append(sheet)

    return odd_sheets, even_sheets


def create_single_sheet_groups(all_sheets, group_size):
    all_sheets = sorted(all_sheets, key=lambda x: x[0])
    groups = [all_sheets[i:i + group_size]
        for i in range(0, len(all_sheets), group_size)]

    if len(groups) > 1 and len(groups[-1]) < 3:
        groups[-2].extend(groups.pop())
    return groups


def calculate_lowest_thickness_weight(params):

    odd_sheets, even_sheets = generate_sheets(params)

    filled_length = sum(
        sheet[2] for sheet in odd_sheets + even_sheets
    )

    lowest_thickness = ct - 0.04
    lowest_stretch_factor = 1.1689

    filled_weight = (
        filled_length
        * cw
        * lowest_thickness
        * lowest_stretch_factor
        * 7850
    ) / 1_000_000_000

    basket_weight = filled_weight + web

    return basket_weight


def adjust_heights_to_target(
    original_hu,
    original_hn,
    target_shq,
    direction
):
    """
    Adjust HU and HN alternately in 0.1 mm steps.

    direction:
        "add"    -> decrease HU and HN
        "remove" -> increase HU and HN

    Returns adjusted HU, adjusted HN and calculated parameters.
    """

    trial_hu = original_hu
    trial_hn = original_hn

    if direction == "add":
        adjustment = -HEIGHT_ADJUSTMENT_STEP
    elif direction == "remove":
        adjustment = HEIGHT_ADJUSTMENT_STEP
    else:
        raise ValueError("Invalid height adjustment direction.")

    print("\nStarting height adjustment...")
    print("Adjustment Direction :", direction.upper())
    print("Target Sheet Quantity:", target_shq)

    for step in range(1, MAX_ADJUSTMENT_STEPS + 1):

        # ----------------------------------------------------
        # FIRST: Adjust Undulation Height
        # ----------------------------------------------------

        trial_hu = round(trial_hu + adjustment, 6)

        if trial_hu <= 0:
            raise ValueError(
                "Undulation height reached an invalid value."
            )

        params = calculate_parameters(trial_hu, trial_hn)
        current_shq = params["shq"]

        print(
            f"Step {step}: HU = {trial_hu:.2f}, "
            f"HN = {trial_hn:.2f}, "
            f"SH_QTY = {current_shq}"
        )

        if current_shq == target_shq:
            return trial_hu, trial_hn, params

        if direction == "add" and current_shq > target_shq:
            raise ValueError(
                "Target sheet quantity skipped during HU adjustment."
            )

        if direction == "remove" and current_shq < target_shq:
            raise ValueError(
                "Target sheet quantity skipped during HU adjustment."
            )

        if not min_sh_qty <= current_shq <= max_sh_qty:
            raise ValueError(
                "Sheet quantity exceeded the permitted range "
                "during HU adjustment."
            )

        # ----------------------------------------------------
        # SECOND: Adjust Notch Height
        # ----------------------------------------------------

        trial_hn = round(trial_hn + adjustment, 6)

        if trial_hn <= 0:
            raise ValueError(
                "Notch height reached an invalid value."
            )

        params = calculate_parameters(trial_hu, trial_hn)
        current_shq = params["shq"]

        print(
            f"Step {step}: HU = {trial_hu:.2f}, "
            f"HN = {trial_hn:.2f}, "
            f"SH_QTY = {current_shq}"
        )

        if current_shq == target_shq:
            return trial_hu, trial_hn, params

        if direction == "add" and current_shq > target_shq:
            raise ValueError(
                "Target sheet quantity skipped during HN adjustment."
            )

        if direction == "remove" and current_shq < target_shq:
            raise ValueError(
                "Target sheet quantity skipped during HN adjustment."
            )

        if not min_sh_qty <= current_shq <= max_sh_qty:
            raise ValueError(
                "Sheet quantity exceeded the permitted range "
                "during HN adjustment."
            )

    raise ValueError(
        "Maximum height adjustment steps reached. "
        "Unable to obtain the required sheet quantity."
    )


def adjust_sheet_quantity(params):

    global hu, hn

    original_hu = hu
    original_hn = hn

    current_shq = params["shq"]

    print("\n" + "=" * 65)
    print("       AUTOMATIC SHEET QUANTITY ADJUSTMENT")
    print("=" * 65)

    print("Initial HU             :", original_hu, "mm")
    print("Initial HN             :", original_hn, "mm")
    print("Initial Sheet Quantity :", current_shq)
    print("Permitted Sheet Range  :", min_sh_qty, "-", max_sh_qty)

    # --------------------------------------------------------
    # CHECK INITIAL SHEET QUANTITY RANGE
    # --------------------------------------------------------

    if not min_sh_qty <= current_shq <= max_sh_qty:
        raise ValueError(
            f"Initial sheet quantity {current_shq} is outside "
            f"the permitted range ({min_sh_qty}-{max_sh_qty})."
        )

    # --------------------------------------------------------
    # EVEN SHEET QUANTITY
    # --------------------------------------------------------

    if current_shq % 2 == 0:

        current_weight = calculate_lowest_thickness_weight(params)

        print("Lowest Thickness Weight:", round(current_weight, 1), "kg")

        if wmin <= current_weight <= wmax:
            print("RESULT: Even sheet quantity and weight accepted.")
            return params

        raise ValueError(
            "Even sheet quantity obtained, but basket weight "
            "is outside the engineering weight range."
        )

    # --------------------------------------------------------
    # ODD SHEET QUANTITY
    # --------------------------------------------------------

    current_weight = calculate_lowest_thickness_weight(params)

    weight_difference = current_weight - wmin

    print("Lowest Thickness Weight :", round(current_weight, 1), "kg")
    print("Minimum Acceptable Weight:", wmin, "kg")
    print("Weight Difference       :", round(weight_difference, 1), "kg")
    print("Weight Difference Limit :", WEIGHT_DIFF_LIMIT, "kg")

    # ========================================================
    # CASE A: ADD ONE SHEET
    # ========================================================

    def try_add_one_sheet():

        print("\nPREFERRED ACTION: ADD ONE SHEET")

        if current_shq >= max_sh_qty:
            raise ValueError(
                f"Cannot add one sheet. Current quantity "
                f"({current_shq}) is greater than or equal to "
                f"maximum permitted quantity ({max_sh_qty})."
            )

        target_shq = current_shq + 1

        adjusted_hu, adjusted_hn, adjusted_params = (
            adjust_heights_to_target(
                original_hu,
                original_hn,
                target_shq,
                "add"
            )
        )

        adjusted_weight = calculate_lowest_thickness_weight(
            adjusted_params
        )

        if not wmin <= adjusted_weight <= wmax:
            raise ValueError(
                f"Added-sheet configuration has an unacceptable "
                f"basket weight ({adjusted_weight:.3f} kg)."
            )

        return adjusted_hu, adjusted_hn, adjusted_params

    # ========================================================
    # CASE B: REMOVE ONE SHEET
    # ========================================================

    if weight_difference > WEIGHT_DIFF_LIMIT:

        print("\nPREFERRED ACTION: REMOVE ONE SHEET")

        if current_shq > min_sh_qty:

            target_shq = current_shq - 1

            try:
                adjusted_hu, adjusted_hn, adjusted_params = (
                    adjust_heights_to_target(
                        original_hu,
                        original_hn,
                        target_shq,
                        "remove"
                    )
                )

                adjusted_weight = calculate_lowest_thickness_weight(
                    adjusted_params
                )

                print(
                    "\nWeight After Sheet Removal:",
                    round(adjusted_weight, 1),
                    "kg"
                )

                # Accept removal if weight remains within range.
                if wmin <= adjusted_weight <= wmax:

                    hu = adjusted_hu
                    hn = adjusted_hn

                    print("\nRESULT: One sheet successfully removed.")
                    print("Updated HU:", hu, "mm")
                    print("Updated HN:", hn, "mm")
                    print("Updated Sheet Quantity:", adjusted_params["shq"])

                    return adjusted_params

                # If below minimum, restart addition from original values.
                if adjusted_weight < wmin:

                    print(
                        "\nRemoved-sheet weight is below minimum."
                    )
                    print(
                        "Discarding removal adjustments and "
                        "restarting with original HU and HN."
                    )

                else:
                    raise ValueError(
                        "Removed-sheet configuration exceeds "
                        "the maximum engineering weight."
                    )

            except ValueError as error:
                print("\nREMOVAL ATTEMPT FAILED:", error)
                raise

        else:
            print(
                "Removal rejected: Current sheet quantity is "
                "not greater than the minimum permitted quantity."
            )

    # ========================================================
    # ADD ONE SHEET
    # ========================================================

    # Used when:
    # 1. Weight difference is within/below the limit.
    # 2. Removal is not permitted.
    # 3. Removal produces weight below the minimum.

    adjusted_hu, adjusted_hn, adjusted_params = try_add_one_sheet()

    hu = adjusted_hu
    hn = adjusted_hn

    print("\nRESULT: One sheet successfully added.")
    print("Updated HU:", hu, "mm")
    print("Updated HN:", hn, "mm")
    print("Updated Sheet Quantity:", adjusted_params["shq"])
    print(
        "Updated Lowest Thickness Weight:",
        round(calculate_lowest_thickness_weight(adjusted_params), 1),
        "kg"
    )

    return adjusted_params


def display_sheets(odd_sheets, even_sheets):
    print("\n" + "-" * 25 + " ODD SHEETS " + "-" * 25 + "    " + "-" * 25 + " EVEN SHEETS " + "-" * 24)
    print(f"{'Sheet No.':>15} " f"{'Height (mm)':>21} " f"{'Length (mm)':>20} "
          f"    " f"{'Sheet No.':>15} " f"{'Height (mm)':>21} " f"{'Length (mm)':>20}")
    print("-" * 62 + "    " + "-" * 62)

    max_rows = max(len(odd_sheets), len(even_sheets))

    for i in range(max_rows):
        if i < len(odd_sheets):
            no, loc, length = odd_sheets[i]
            odd_text = f"{no:>10} {loc:>21.2f} {length:>20.0f}"
        else:
            odd_text = f"{'':>10} {'':>21} {'':>20}"

        if i < len(even_sheets):
            no, loc, length = even_sheets[i]
            even_text = f"{no:>15} {loc:>21.2f} {length:>20.0f}"
        else:
            even_text = f"{'':>15} {'':>21} {'':>20}"
        print(odd_text + "    " + even_text)


def calculate_pair_c_value(sh1_length, sh2_length, odd_even, same_direction, p, wnc, tol):
    if same_direction: #Same Direction
        if odd_even:
            shm = sh2_length % p #C Value for Odd-Even & Even-Odd Sheets
        else:
            shm = p - (sh2_length % p) #C Value for Odd-Odd & Even-Even Sheets
    else: #Opposite Direction
        if odd_even:
            shm = p - ((sh1_length + sh2_length - wnc - p / 2) % p) #C Value for Odd-Even & Even-Odd Sheets
        else:
            shm = p - ((sh1_length + sh2_length - wnc) % p) #C Value for Odd-Odd & Even-Even Sheets

    if shm <= tol or (p - shm) <= tol:
        return 0
    return round(shm, 0)


def find_zero_shm_notch_width(all_sheets, params):
    if len(all_sheets) < 2 or len(all_sheets) % 2 != 0:
        raise ValueError("Odd-Even matching requires an even number of sheets.")

    first_sheet = all_sheets[0]
    last_sheet = all_sheets[-1]
    initial_wnc = params["wnc"]
    pitch = params["p"]
    tolerance = params["tol"]

    # A full pitch cycle is sufficient to test the 2 mm notch-width steps.
    max_iterations = int(pitch // 2) + 3
    for iteration in range(max_iterations):
        candidate_wnc = initial_wnc + (2 * iteration)
        c_value = calculate_pair_c_value(
            first_sheet[2], last_sheet[2], True, False,
            pitch, candidate_wnc, tolerance
        )
        if c_value == 0:
            return candidate_wnc, iteration, first_sheet, last_sheet

    raise ValueError(
        "Unable to obtain zero SHM by increasing corrected notch width "
        f"in 2 mm steps within one pitch cycle (pitch={pitch} mm, "
        f"tolerance={tolerance} mm)."
    )


def calculate_shear_length(sh1_length, sh2_length, c_value):
    return sh1_length + sh2_length + 70 + c_value


def check_single_sheet_limit(groups, max_shear_length):
    for group in groups:
        max_sheet_length = max(sheet[2] for sheet in group)
        if max_sheet_length + 70 > max_shear_length:
            return False
    return True


def check_two_sheet_shear_limit(matched_table, max_shear_length):
    return any(row["shear_length"] > max_shear_length
        for row in matched_table)


def calculate_single_sheet_heal(groups):
    table = []

    for group_number, group in enumerate(groups, start=1):
        max_sheet = max(group, key=lambda x: x[2])
        heal_length = max_sheet[2] + 70

        for sheet in group:
            table.append({
                "group": group_number,
                "sh_no": sheet[0],
                "sh1_length": sheet[2],
                "heal_length": heal_length,
            })

        if group_number < len(groups):
            table.append(None)

    return table


def display_single_sheet_heal(table):
    print("\n" + "=" * 65)
    print("              SINGLE SHEET HEAL CUTTING CALCULATION")
    print("=" * 65)
    print(
        f"{'SH No.':>10}"
        f"{'SH1 Length (mm)':>22}"
        f"{'HEAL Length (mm)':>22}"
    )
    print("-" * 65)

    for row in table:
        if row is None:
            print()
            continue

        print(
            f"{row['sh_no']:>10}"
            f"{row['sh1_length']:>22.0f}"
            f"{row['heal_length']:>22.0f}"
        )

    print("=" * 65)


def run_single_sheet_plan(odd_sheets, even_sheets, params):
    all_sheets = sorted(odd_sheets + even_sheets, key=lambda x: x[0])
    groups = create_single_sheet_groups(all_sheets, params["group_size"])
    group_results = calculate_single_sheet_heal(groups)
    display_single_sheet_heal(group_results)

    limit_ok = check_single_sheet_limit(
        groups, params["max_shear_length"]
    )

    print("\nMaximum Machine Shearing Length :",
          params["max_shear_length"], "mm")
    print("\nSingle Sheet HEAL Limit Check")
    print("-" * 60)

    if limit_ok:
        print("RESULT : All single-sheet groups are within")
        print("        the machine shearing limit.")
    else:
        print("RESULT : WARNING - A single-sheet group also")
        print("        exceeds the machine shearing limit.")

    return group_results


def create_matched_sheet_table(matched_pairs, method, p, wnc, tol):
    same_direction = "Same Direction" in method
    odd_even = "Odd-Even" in method or "Even-Odd" in method
    table = []

    for sh1, sh2 in matched_pairs:
        sh1_no, sh1_length = sh1[0], sh1[2]
        sh2_no, sh2_length = sh2[0], sh2[2]

        c_value = calculate_pair_c_value(
            sh1_length, sh2_length, odd_even,
            same_direction, p, wnc, tol
        )
        shear_length = calculate_shear_length(
            sh1_length, sh2_length, c_value
        )

        table.append({
            "sh1_no": sh1_no,
            "sh1_length": sh1_length,
            "sh2_no": sh2_no,
            "sh2_length": sh2_length,
            "shear_length": shear_length,
            "c_value": c_value,
        })

    return table


def collect_heal_results(four_sheet_groups, two_sheet_table, stage):
    results = []

    for group in four_sheet_groups:
        results.append({
            "stage": stage,
            "scheme": 4,
            "sh1_no": group["sh1_no"],
            "sh1_length": group["sh1_length"],
            "sh2_no": group["sh2_no"],
            "sh2_length": group["sh2_length"],
            "sh3_no": group["sh3_no"],
            "sh3_length": group["sh3_length"],
            "sh4_no": group["sh4_no"],
            "sh4_length": group["sh4_length"],
            "c_value": group["c_value"],
            "g_value": group["g_value"],
            "heal_length": group["heal_length"],
        })

    for pair in two_sheet_table:
        results.append({
            "stage": stage,
            "scheme": 2,
            "sh1_no": pair["sh1_no"],
            "sh1_length": pair["sh1_length"],
            "sh2_no": pair["sh2_no"],
            "sh2_length": pair["sh2_length"],
            "sh3_no": None,
            "sh3_length": None,
            "sh4_no": None,
            "sh4_length": None,
            "c_value": pair["c_value"],
            "g_value": None,
            "heal_length": pair["shear_length"],
        })

    return results


def display_final_heal_table(all_results):
    if not all_results:
        print("\nNo HEAL matching results available.")
        return

    schemes_used = {row["scheme"] for row in all_results}
    max_scheme = max(schemes_used)

    print("\n" + "=" * 120)
    print(38*" ","Sheet Match & HEAL Shear Length Calculation")
    print("=" * 120)

    if max_scheme == 2:
        print(
            f"{'SH1 No.':>9}{'SH1 Length':>13}"
            f"{'SH2 No.':>9}{'SH2 Length':>13}"
            f"{'HEAL Length':>15}{'C':>10}"
        )
        print("-" * 69)
        previous_stage = None

        for row in all_results:
            current_stage = row["stage"]
            if previous_stage is not None and current_stage != previous_stage:
                print()

            print(
                f"{row['sh1_no']:>9}"
                f"{row['sh1_length']:>13.0f}"
                f"{row['sh2_no']:>9}"
                f"{row['sh2_length']:>13.0f}"
                f"{row['heal_length']:>15.0f}"
                f"{row['c_value']:>10.0f}"
            )
            previous_stage = current_stage

    else:
        print(
            f"{'SH1 No.':>9}{'SH1 Length':>13}"
            f"{'SH2 No.':>9}{'SH2 Length':>13}"
            f"{'SH3 No.':>9}{'SH3 Length':>13}"
            f"{'SH4 No.':>9}{'SH4 Length':>13}"
            f"{'C':>8}{'G':>8}{'HEAL Length':>14}"
        )
        print("-" * 120)

        def display_value(value, width, decimals=False):
            if value is None:
                return f"{'':>{width}}"
            if decimals:
                return f"{value:>{width}.0f}"
            return f"{value:>{width}}"

        previous_stage = None

        for row in all_results:
            current_stage = row["stage"]
            if previous_stage is not None and current_stage != previous_stage:
                print()

            print(
                display_value(row["sh1_no"], 9)
                + display_value(row["sh1_length"], 13, True)
                + display_value(row["sh2_no"], 9)
                + display_value(row["sh2_length"], 13, True)
                + display_value(row["sh3_no"], 9)
                + display_value(row["sh3_length"], 13, True)
                + display_value(row["sh4_no"], 9)
                + display_value(row["sh4_length"], 13, True)
                + display_value(row["c_value"], 8, True)
                + display_value(row["g_value"], 8, True)
                + display_value(row["heal_length"], 14, True)
            )
            previous_stage = current_stage


def combine_four_sheet_pairs(pair_table, max_shear_length, qty):

    threshold = int((max_shear_length - 95) / 2)

    four_sheet_groups = []
    remaining_pairs = []

    def is_pair_eligible(pair):
        return int(pair["shear_length"] - 70) <= threshold

    def create_four_sheet_group(pair_a, pair_b):

        a1, a2 = pair_a["sh1_no"], pair_a["sh2_no"]
        b1, b2 = pair_b["sh1_no"], pair_b["sh2_no"]

        # Four different sheets are required for a normal group.
        if len({a1, a2, b1, b2}) != 4:
            return None

        # Preserve the opposite-direction parity condition.
        if a2 % 2 == b1 % 2:
            return None

        sh1_length = pair_a["sh1_length"]
        sh2_length = pair_a["sh2_length"]
        sh3_length = pair_b["sh1_length"]
        sh4_length = pair_b["sh2_length"]

        c_value = pair_a["c_value"]
        g_value = pair_b["c_value"]

        heal_length = (
            sh1_length + sh2_length
            + sh3_length + sh4_length
            + 70 + 25 + c_value + g_value
        )

        if heal_length > max_shear_length:
            return None

        return {
            "sh1_no": a1,
            "sh1_length": sh1_length,
            "sh2_no": a2,
            "sh2_length": sh2_length,
            "sh3_no": b1,
            "sh3_length": sh3_length,
            "sh4_no": b2,
            "sh4_length": sh4_length,
            "c_value": c_value,
            "g_value": g_value,
            "heal_length": heal_length,
        }

    def create_repeated_pair_group(pair):

        sh1_no = pair["sh1_no"]
        sh2_no = pair["sh2_no"]

        sh1_length = pair["sh1_length"]
        sh2_length = pair["sh2_length"]

        c_value = pair["c_value"]

        heal_length = (
            2 * (sh1_length + sh2_length)
            + 70 + 25 + 2 * c_value
        )

        if heal_length > max_shear_length:
            return None

        return {
            "sh1_no": sh1_no,
            "sh1_length": sh1_length,
            "sh2_no": sh2_no,
            "sh2_length": sh2_length,
            "sh3_no": sh1_no,
            "sh3_length": sh1_length,
            "sh4_no": sh2_no,
            "sh4_length": sh2_length,
            "c_value": c_value,
            "g_value": c_value,
            "heal_length": heal_length,
        }

    # Process pairs in fixed consecutive groups.
    i = 0

    while i < len(pair_table):

        pair_a = pair_table[i]

        # A final unmatched pair is repeated as a four-sheet group.
        if i == len(pair_table) - 1:

            if is_pair_eligible(pair_a):
                repeated_group = create_repeated_pair_group(pair_a)

                if repeated_group is not None:
                    four_sheet_groups.append(repeated_group)
                else:
                    remaining_pairs.append(pair_a)
            else:
                remaining_pairs.append(pair_a)

            i += 1
            continue

        pair_b = pair_table[i + 1]

        # Attempt only the prescribed consecutive pair combination.
        if (
            is_pair_eligible(pair_a)
            and is_pair_eligible(pair_b)
        ):

            group = create_four_sheet_group(pair_a, pair_b)

            if group is not None:
                four_sheet_groups.append(group)
            else:
                remaining_pairs.extend([pair_a, pair_b])

        else:
            remaining_pairs.extend([pair_a, pair_b])

        # Move to the next fixed pair group.
        i += 2

    return four_sheet_groups, remaining_pairs


def run_matching(odd_sheets, even_sheets, params):
    all_sheets = sorted(odd_sheets + even_sheets, key=lambda x: x[0])
    total_sheets = len(all_sheets)

    print("\n" + "=" * 68)
    print("             FIXED ODD-EVEN OPPOSITE-DIRECTION MATCHING")
    print("=" * 68)

    if total_sheets < 2:
        print("WARNING: At least two sheets are required for matching.")
        return None

    if total_sheets % 2 != 0:
        print("WARNING: The generated sheet quantity is odd:", total_sheets)
        print("The new matching process requires an even sheet quantity.")
        print("Complete the approved sheet-quantity adjustment before matching.")
        return None

    try:
        adjusted_wnc, iterations, first_sheet, last_sheet = (
            find_zero_shm_notch_width(all_sheets, params)
        )
    except ValueError as error:
        print("MATCHING STOPPED:", error)
        return None

    print("Initial Corrected Notch Width :", round(params["wnc"], 1), "mm")
    print("Notch Width Increment         : 2.00 mm per iteration")
    print("Iterations Required           :", iterations)
    nof = round((adjusted_wnc-params["wnc"])/2)
    print("Notch Offset                  :",nof, "mm")
    print("Adjusted Corrected Notch Width:", round(adjusted_wnc, 1), "mm")
    print("Reference Pair                :", first_sheet[0], "-", last_sheet[0])
    print("Reference Pair SHM            : 0 mm")
    
    # Pair odd sheets with even sheets in reverse order.
    # Example: (1, n), (3, n-2), (5, n-4)...

    matched_pairs = [
        (odd_sheets[index], even_sheets[-(index + 1)])
        for index in range(len(odd_sheets))
    ]

    matched_table = create_matched_sheet_table(
        matched_pairs, "Odd-Even Opposite Direction",
        params["p"], adjusted_wnc, params["tol"]
    )

    # Verify that the common notch-width adjustment gives zero SHM
    # throughout the complete inward-matching sequence.
    nonzero_pairs = [row for row in matched_table if row["c_value"] != 0]
    if nonzero_pairs:
        print("WARNING: The common notch width did not produce zero SHM for")
        print("all inward pairs. Matching has been stopped for review.")
        for row in nonzero_pairs:
            print(
                f"  Pair {row['sh1_no']}-{row['sh2_no']}: "
                f"C/SHM = {row['c_value']} mm"
            )
        return None

    print("Total Odd-Even Pairs Formed   :", len(matched_table))
    print("SHM = 0 Pairs                 :", len(matched_table))

    print("\nApplying the existing four-sheet grouping conditions...")
    four_sheet_groups, remaining_two_sheet_pairs = combine_four_sheet_pairs(
        matched_table, params["max_shear_length"], params["qty"]
    )
    print("Four-Sheet Groups Formed      :", len(four_sheet_groups))
    print("Remaining Two-Sheet Pairs    :", len(remaining_two_sheet_pairs))

    all_heal_results = collect_heal_results(
        four_sheet_groups, remaining_two_sheet_pairs, stage=1
    )
    display_final_heal_table(all_heal_results)

    if check_two_sheet_shear_limit(
        remaining_two_sheet_pairs, params["max_shear_length"]
    ):
        print("\nWARNING: One or more remaining two-sheet HEAL lengths exceed")
        print("the machine shearing limit. Review the HEAL grouping results.")
    else:
        print("\nAll remaining two-sheet HEAL lengths are within the machine limit.")

    return {
        "heal_results": all_heal_results,
        "adjusted_wnc": adjusted_wnc,
        "iterations": iterations,
        "notch_offset": nof
    }


def calculate_wastage_percentage(odd_sheets, even_sheets, all_heal_results):
    total_sheet_length = sum(sheet[2] for sheet in odd_sheets + even_sheets)

    # Apply special weighting only to the HEAL length used in this
    # wastage calculation. The displayed/final HEAL cutting lengths remain unchanged.
    total_heal_length = 0.0
    half_weight_rows = 0
    quarter_weight_rows = 0

    for row in all_heal_results:
        heal_length = row["heal_length"]
        scheme = row.get("scheme")

        if (scheme == 2
            and row.get("sh1_no") is not None
            and row.get("sh1_no") == row.get("sh2_no")):
            # Repeated two-sheet pair: count 50% of its HEAL length.
            total_heal_length += heal_length * 0.50
            half_weight_rows += 1

        elif (scheme == 4
            and row.get("sh1_no") is not None
            and row.get("sh1_no") == row.get("sh2_no")
            == row.get("sh3_no") == row.get("sh4_no")):
            # All four sheet references are identical: count 25% of its HEAL length.
            total_heal_length += heal_length * 0.25
            quarter_weight_rows += 1

        else:
            total_heal_length += heal_length

    wastage_length = int(total_heal_length) - int(total_sheet_length)

    if total_heal_length <= 0:
        wastage_percentage = 0.0
    else:
        wastage_percentage = (wastage_length / total_sheet_length) * 100

    print("\n" + "=" * 60)
    print("                 MATERIAL WASTAGE SUMMARY")
    print("=" * 60)
    print(f"Total Generated Sheet Length : {total_sheet_length:.0f} mm")
    print(f"Adjusted HEAL Cutting Length : {total_heal_length:.0f} mm")
    if half_weight_rows:
        print(f"2-sheet pairs weighted at 50%: {half_weight_rows}")
    if quarter_weight_rows:
        print(f"4-sheet groups weighted at 25%: {quarter_weight_rows}")
    print(f"Total Wastage Length         : {wastage_length:.0f} mm")
    print(f"Wastage Percentage           : {wastage_percentage:.1f} %")

    return {
        "total_sheet_length": total_sheet_length,
        "total_heal_length": total_heal_length,
        "wastage_length": wastage_length,
        "wastage_percentage": wastage_percentage,
        "half_weight_rows": half_weight_rows,
        "quarter_weight_rows": quarter_weight_rows,
    }