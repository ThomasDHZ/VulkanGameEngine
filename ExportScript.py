import bpy
from bpy_extras.io_utils import ExportHelper

SLOT_FORMAT = {
    "baseColorTexture":         ("bc7-srgb",  {"--mipmap"},                    "Albedo"),
    "emissiveTexture":          ("bc6h",      {"--mipmap"},                    "Emissive"),
    "normalTexture":            ("bc7-unorm", {"--mipmap", "--normal-map"},    "Normal"),
    "occlusionTexture":         ("bc7-unorm", {"--mipmap"},                    "Occlusion"),
    "metallicRoughnessTexture": ("bc7-unorm", {"--mipmap"},                    "MetallicRoughness"),
}

class PublishGltf(bpy.types.Operator, ExportHelper):
    bl_idname = "export_scene.publish_gltf"
    bl_label = "Publish glTF (KTX2 BasisU)"
    filename_ext = ".gltf"
    filter_glob: bpy.props.StringProperty(default="*.gltf")

    def execute(self, context):
        filepath = self.filepath

    for material in bpy.data.materials:
        print(material.name)

    # Materials on a specific object
    for object in bpy.data.objects:
        for slot in object.material_slots:
            if slot.material:
                print(slot.material.name)

    # Materials on mesh data (deduplicated)
    for object in bpy.context.scene.objects:
        if object.type == 'MESH':
            for material in obj.data.materials:
                if material:
                    print(mat.name)

        bpy.ops.export_scene.gltf(
            filepath=filepath,
            export_format='GLTF_SEPARATE',
            export_apply=True,
            export_image_add_compressed_images=True,
            export_compressed_images_type='KTX2',
            export_compressed_images_fallback=True,
        )

        print(f"Exported: {filepath}")
        return {'FINISHED'}

def BuildTextures(gltf_data):
    mesh_names = {x: m.get("name", f"Mesh_{i}") for x, mesh in enumerate(gltf_data.get("meshes", []))}
    texture_roles = {}
    
    for mat_idx, mat in enumerate(gltf_data.get("materials", [])):
        obj_name = f"Material_{mat_idx}"
        
        for mesh_idx, mesh in enumerate(gltf_data.get("meshes", [])):
            
            for prim in mesh.get("primitives", []):
                
                if prim.get("material") == mat_idx:
                    
                    obj_name = mesh_names[mesh_idx]
                    break
    
def menu_func_export(self, context):
    self.layout.operator(PublishGltf.bl_idname, text="Publish glTF (KTX2 BasisU)")


def register():
    bpy.utils.register_class(PublishGltf)
    bpy.types.TOPBAR_MT_file_export.append(menu_func_export)


def unregister():
    bpy.utils.unregister_class(PublishGltf)
    bpy.types.TOPBAR_MT_file_export.remove(menu_func_export)


register()   