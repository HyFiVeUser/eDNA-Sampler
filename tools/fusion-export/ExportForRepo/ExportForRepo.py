"""
ExportForRepo - Fusion script

Exports the open assembly into the repository layout of one hardware version:

    <chosen folder>/
        cad/step/<Assembly>.step       whole assembly
        cad/step/<part>.step           one file per custom part
        print/stl/<part>.stl           one file per custom part (binary, high quality)
        parts_export.csv               part list: name, quantity, bodies, material, mass, files

Choose hardware/sase-v2 or hardware/bluerobotics of the repository as the folder.
Purchased parts (vendor models) are skipped: edit SKIP_PREFIXES below.
Components without bodies (pure sub-assemblies) are skipped.
"""

import adsk.core
import adsk.fusion
import csv
import os
import re
import traceback

# ---------------------------------------------------------------- settings
# Components whose name starts with one of these are treated as purchased parts:
# they are listed in parts_export.csv but not exported.
SKIP_PREFIXES = [
    'BR-',                 # Blue Robotics tube, flange
    'WTE3',                # Blue Robotics end cap
    '25d-metal-gearmotor', # Pololu motor
    '100_series_pump',     # Williamson pump head
    'Blu-Sub',             # M10 switch
    'battery_pack',
    'X_ring',
    'acrylic_tube',
    'BlueRobotics_',       # Blue Robotics parts after renaming in Fusion
    '52384-',              # Williamson pump head sub-parts
    '52417-',
    '1.6mm tube',          # pump head tubing
    'micro 4',             # pump head part
]

# File names used in the repository (Fusion component name -> file name).
# Not needed any more once the components are renamed in Fusion itself.
RENAME = {
    # SASe V2 (adapted SASe)
    'Sase_Lid_cor_dim': 'sase_lid',
    'fixed_endcap_cor_dim': 'sase_end_cap_fixed',
    'Konfiguration 1': 'sase_end_cap_flanged',
    'flanged_Endcap_cor_dim': 'sase_end_cap_flanged',
    'motorSleeve_left_new': 'sase_motor_sleeve_left',
    'motorSleeve_right_new': 'sase_motor_sleeve_right',
    'Battery_Housing_redesigned': 'sase_chassis',
    'new_battery_lid': 'sase_cover_battery',
    'Sylphium_fliter_bottom_part': 'sase_filter_holder_base',
    'NewLid': 'sase_filter_holder_lid',
    'acrylic_window': 'sase_acrylic_window',
    # Blue Robotics version
    'EndCap_Pump': 'br_end_cap_pump',
    'Motor_sleeve_BR': 'br_motor_sleeve',
    'RAILS_individual_115': 'br_rail_115mm',
    'Tray_individual_3_Corner': 'br_tray_battery',
    'Tray_rect_individual_OSBK': 'br_tray_electronics',
    'Batteriehalturung': 'br_retainer_battery',
}

EXPORT_STEP = True
EXPORT_STL = True
EXPORT_ASSEMBLY_STEP = True
# ------------------------------------------------------------------------

_app = None
_ui = None


def safe_name(name):
    name = RENAME.get(name, name)
    name = re.sub(r'\s+v\d+$', '', name)          # strip Fusion version suffix " v12"
    name = re.sub(r'[^A-Za-z0-9._-]+', '_', name)  # no spaces/umlauts in repo file names
    return name.strip('_') or 'unnamed'


def is_purchased(name):
    return any(name.startswith(p) for p in SKIP_PREFIXES)


def run(context):
    global _app, _ui
    try:
        _app = adsk.core.Application.get()
        _ui = _app.userInterface

        design = adsk.fusion.Design.cast(_app.activeProduct)
        if not design:
            _ui.messageBox('Please open a design (assembly) first.')
            return

        dlg = _ui.createFolderDialog()
        dlg.title = 'Choose the version folder of the repository (e.g. hardware/bluerobotics)'
        if dlg.showDialog() != adsk.core.DialogResults.DialogOK:
            return
        out = dlg.folder

        step_dir = os.path.join(out, 'cad', 'step')
        stl_dir = os.path.join(out, 'print', 'stl')
        os.makedirs(step_dir, exist_ok=True)
        os.makedirs(stl_dir, exist_ok=True)

        em = design.exportManager
        root = design.rootComponent
        rows = []
        used = set()
        errors = []

        # whole assembly
        if EXPORT_ASSEMBLY_STEP:
            asm_name = safe_name(_app.activeDocument.name)
            path = os.path.join(step_dir, asm_name + '.step')
            em.execute(em.createSTEPExportOptions(path, root))

        comps = [c for c in design.allComponents if c != root]
        progress = _ui.createProgressDialog()
        progress.show('Export', 'Exporting %v of %m parts ...', 0, len(comps), 1)

        for i, comp in enumerate(comps):
            progress.progressValue = i
            if progress.wasCancelled:
                break
            adsk.doEvents()

            qty = root.allOccurrencesByComponent(comp).count
            bodies = comp.bRepBodies.count
            purchased = is_purchased(comp.name)

            name = safe_name(comp.name)
            base, n = name, 2
            while name in used:                 # two components with the same name
                name = '%s_%d' % (base, n)
                n += 1
            used.add(name)

            try:
                material = comp.material.name if comp.material else ''
            except Exception:
                material = ''
            try:
                mass_g = round(comp.physicalProperties.mass * 1000, 1) if bodies else ''
            except Exception:
                mass_g = ''

            step_file = stl_file = ''
            if bodies and not purchased:
                try:
                    if EXPORT_STEP:
                        step_file = os.path.join('cad', 'step', name + '.step')
                        em.execute(em.createSTEPExportOptions(os.path.join(out, step_file), comp))
                    if EXPORT_STL:
                        stl_file = os.path.join('print', 'stl', name + '.stl')
                        opt = em.createSTLExportOptions(comp, os.path.join(out, stl_file))
                        opt.isBinaryFormat = True
                        opt.meshRefinement = adsk.fusion.MeshRefinementSettings.MeshRefinementHigh
                        opt.sendToPrintUtility = False
                        em.execute(opt)
                except Exception:
                    errors.append(comp.name)

            rows.append([comp.name, name, qty, bodies,
                         'purchased' if purchased else ('assembly only' if not bodies else 'custom'),
                         material, mass_g,
                         step_file.replace('\\', '/'), stl_file.replace('\\', '/')])

        progress.hide()

        with open(os.path.join(out, 'parts_export.csv'), 'w', newline='', encoding='utf-8') as f:
            w = csv.writer(f)
            w.writerow(['Fusion name', 'File name', 'Qty in assembly', 'Bodies', 'Type',
                        'Material', 'Mass (g)', 'STEP', 'STL'])
            w.writerows(sorted(rows, key=lambda r: (r[4], r[0].lower())))

        exported = sum(1 for r in rows if r[4] == 'custom')
        msg = 'Done: %d parts exported to\n%s\n\nPart list: parts_export.csv' % (exported, out)
        if errors:
            msg += '\n\nFailed: ' + ', '.join(errors)
        _ui.messageBox(msg)

    except Exception:
        if _ui:
            _ui.messageBox('Failed:\n{}'.format(traceback.format_exc()))
