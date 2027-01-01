"""Create the UE 5.8 material for the pre-exported Blender kit. Run via Launch.bat."""
import unreal as ue

path = "/Game/M_Transit07"
if not ue.EditorAssetLibrary.does_asset_exist(path):
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Transit07", "/Game", ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    lib = ue.MaterialEditingLibrary

    def node(kind, x, y):
        return lib.create_material_expression(mat, kind, x, y)

    def wire(src, output, dst, pin):
        if not lib.connect_material_expressions(src, output, dst, pin):
            raise RuntimeError("Material connection failed " + output + " -> " + pin)

    def connect(src, prop):
        if not lib.connect_material_property(src, "", prop):
            raise RuntimeError("Material output failed")

    # Vertex colour is linear RGB. UV0 carries the Blender surface properties.
    vc = node(ue.MaterialExpressionVertexColor, -1030, 0)
    connect(vc, ue.MaterialProperty.MP_BASE_COLOR)
    uv = node(ue.MaterialExpressionTextureCoordinate, -720, -380)
    for red, prop, y in [(True, ue.MaterialProperty.MP_ROUGHNESS, -360),
                         (False, ue.MaterialProperty.MP_METALLIC, -510)]:
        mask = node(ue.MaterialExpressionComponentMask, -380, y)
        for key, state in [('r', red), ('g', not red), ('b', False), ('a', False)]:
            mask.set_editor_property(key, state)
        wire(uv, "", mask, "")
        connect(mask, prop)
    gain = node(ue.MaterialExpressionMultiply, -820, 160)
    wire(vc, "A", gain, "A")
    gain.set_editor_property("const_b", 10.0)
    fill = node(ue.MaterialExpressionAdd, -610, 160)
    wire(gain, "", fill, "A")
    fill.set_editor_property("const_b", 0.055)
    glow = node(ue.MaterialExpressionMultiply, -405, 90)
    wire(vc, "", glow, "A")
    wire(fill, "", glow, "B")
    connect(glow, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, False):
        raise RuntimeError("Could not save Transit material")
