"""Generate the shared Unreal material from source on first launch."""
import unreal as ue

path = "/Game/M_PearlTransit"
if not ue.EditorAssetLibrary.does_asset_exist(path):
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_PearlTransit", "/Game", ue.Material, ue.MaterialFactoryNew())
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
    vc = node(ue.MaterialExpressionVertexColor, -920, 0)
    connect(vc, ue.MaterialProperty.MP_BASE_COLOR)
    # Separate the coloured light strips from ceramic surfaces via vertex alpha.
    gain = node(ue.MaterialExpressionMultiply, -670, 230)
    wire(vc, "A", gain, "A")
    gain.set_editor_property("const_b", 5.0)
    fill = node(ue.MaterialExpressionAdd, -480, 230)
    wire(gain, "", fill, "A")
    fill.set_editor_property("const_b", 0.22)
    glow = node(ue.MaterialExpressionMultiply, -250, 180)
    wire(vc, "", glow, "A")
    wire(fill, "", glow, "B")
    connect(glow, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    for prop, value, y in [(ue.MaterialProperty.MP_ROUGHNESS, .29, 450),
                           (ue.MaterialProperty.MP_METALLIC, .21, 550)]:
        scalar = node(ue.MaterialExpressionConstant, -220, y)
        scalar.set_editor_property("r", value)
        connect(scalar, prop)
    lib.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, False):
        raise RuntimeError("Could not save Pearl material")
