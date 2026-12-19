"""
Skelly Console — Blender Cycles Hardware Asset Generator (V6.0)
===============================================================
Procedurally models and renders photorealistic dark-metal studio hardware
filmstrips and textures directly into assets/hardware/ for SkellyLookAndFeel.

Usage (Windows / macOS / Linux):
    blender --background --python tools/blender/generate_skelly_hardware.py

Or double-click:
    scripts/render_assets.bat

Outputs (in assets/hardware/):
    - knob_preamp_128.png   (128x16384 vertical filmstrip, 128 frames)
    - knob_master_128.png   (192x24576 vertical filmstrip, 128 frames)
    - fader_cap.png         (96x144 brushed aluminum fader cap + cast shadow)
    - chassis_grain_tile.png (512x512 seamless dark anodized metal grain)
    - screw_hex.png         (64x64 countersunk black-oxide hex screw)
"""

import math
import os
import sys
from pathlib import Path

import bpy
import bmesh

REPO_ROOT = Path(__file__).resolve().parents[2]
OUT_DIR = REPO_ROOT / "assets" / "hardware"
TMP_DIR = OUT_DIR / "_tmp_frames"
OUT_DIR.mkdir(parents=True, exist_ok=True)
TMP_DIR.mkdir(parents=True, exist_ok=True)

NUM_FRAMES = 128
ANGLE_START_DEG = 135.0    # Blender Z rotation (+135 -> -135 = clockwise sweep)
ANGLE_END_DEG = -135.0


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def configure_cycles(res_x, res_y, samples=48):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = samples
    scene.cycles.use_denoising = True
    try:
        scene.cycles.denoiser = "OPENIMAGEDENOISE"
    except Exception:
        pass
    scene.cycles.max_bounces = 6
    scene.cycles.diffuse_bounces = 2
    scene.cycles.glossy_bounces = 4
    scene.cycles.transparent_max_bounces = 4

    # Prefer GPU if available, safely fall back to CPU
    try:
        prefs = bpy.context.preferences.addons["cycles"].preferences
        for dev_type in ("OPTIX", "CUDA", "HIP", "METAL"):
            try:
                prefs.compute_device_type = dev_type
                prefs.get_devices()
                if any(d.type == dev_type for d in prefs.devices):
                    for d in prefs.devices:
                        d.use = True
                    scene.cycles.device = "GPU"
                    break
            except Exception:
                continue
    except Exception:
        scene.cycles.device = "CPU"

    scene.render.resolution_x = res_x
    scene.render.resolution_y = res_y
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.view_settings.view_transform = "AgX" if "AgX" in [i.identifier for i in scene.view_settings.bl_rna.properties["view_transform"].enum_items] else "Filmic"
    scene.view_settings.look = "None"


def setup_studio_lighting(ortho_scale=2.6):
    scene = bpy.context.scene

    # Dark neutral studio environment
    world = bpy.data.worlds.new("SkellyStudioWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.015, 0.019, 0.022, 1.0)
        bg.inputs[1].default_value = 0.35

    # Orthographic top-down camera
    cam_data = bpy.data.cameras.new("OrthoCam")
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = ortho_scale
    cam = bpy.data.objects.new("OrthoCam", cam_data)
    scene.collection.objects.link(cam)
    cam.location = (0.0, 0.0, 5.0)
    cam.rotation_euler = (0.0, 0.0, 0.0)
    scene.camera = cam

    # Top-left 125-deg Key Light (matches SkellyLookAndFeel lighting angle)
    key_data = bpy.data.lights.new("KeyLight", type="AREA")
    key_data.energy = 140.0
    key_data.shape = "RECTANGLE"
    key_data.size = 3.2
    key_data.size_y = 2.0
    key_data.color = (0.96, 0.98, 1.0)
    key = bpy.data.objects.new("KeyLight", key_data)
    scene.collection.objects.link(key)
    key.location = (-2.6, 2.4, 3.8)
    key.rotation_euler = (math.radians(-32), math.radians(-34), math.radians(-25))

    # Subtle bottom-right cool rim light to separate black metal from dark chassis
    rim_data = bpy.data.lights.new("RimLight", type="AREA")
    rim_data.energy = 38.0
    rim_data.size = 2.6
    rim_data.color = (0.68, 0.86, 0.96)
    rim = bpy.data.objects.new("RimLight", rim_data)
    scene.collection.objects.link(rim)
    rim.location = (2.8, -2.5, 2.2)
    rim.rotation_euler = (math.radians(48), math.radians(38), 0.0)

    # Shadow catcher floor plane
    bpy.ops.mesh.primitive_plane_add(size=8.0, location=(0.0, 0.0, 0.0))
    floor = bpy.context.active_object
    floor.name = "ShadowCatcher"
    floor.is_shadow_catcher = True


def make_anodized_metal_mat(name, base_rgb=(0.032, 0.038, 0.044), metallic=0.92, roughness=0.28, bump_strength=0.06):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()

    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.inputs["Base Color"].default_value = (*base_rgb, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness

    tex_coord = nt.nodes.new("ShaderNodeTexCoord")
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 90.0
    noise.inputs["Detail"].default_value = 8.0
    noise.inputs["Roughness"].default_value = 0.65

    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = bump_strength
    bump.inputs["Distance"].default_value = 0.005

    nt.links.new(tex_coord.outputs["Object"], noise.inputs["Vector"])
    nt.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    return mat


def make_emerald_led_mat(name="SkellyEmeraldLED", strength=4.2):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    em = nt.nodes.new("ShaderNodeEmission")
    em.inputs["Color"].default_value = (0.04, 0.92, 0.52, 1.0)
    em.inputs["Strength"].default_value = strength
    nt.links.new(em.outputs["Emission"], out.inputs["Surface"])
    return mat


def build_knurled_knob(is_master=False):
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    body_mat = make_anodized_metal_mat("KnobAnodized", (0.036, 0.043, 0.050), metallic=0.94, roughness=0.26)
    cap_silver_mat = make_anodized_metal_mat("KnobBrushedSilver", (0.74, 0.78, 0.82), metallic=0.98, roughness=0.19, bump_strength=0.025)
    rim_mat = make_anodized_metal_mat("KnobChamfer", (0.88, 0.91, 0.94), metallic=0.99, roughness=0.12, bump_strength=0.01)
    led_mat = make_emerald_led_mat()

    radius = 0.95 if is_master else 0.88
    height = 0.62 if is_master else 0.72
    knurl_count = 48 if is_master else 36

    # Main skirt cylinder
    bpy.ops.mesh.primitive_cylinder_add(vertices=knurl_count * 2, radius=radius, depth=height, location=(0, 0, height * 0.5))
    skirt = bpy.context.active_object
    skirt.name = "KnobSkirt"
    skirt.parent = root

    # Add machined knurling ridges around perimeter
    bm = bmesh.new()
    bm.from_mesh(skirt.data)
    for v in bm.verts:
        if 0.06 < v.co.z < height - 0.10:
            ang = math.atan2(v.co.y, v.co.x)
            ridge = 1.0 + (0.026 if math.cos(ang * knurl_count) > 0 else -0.014)
            v.co.x *= ridge
            v.co.y *= ridge
    bm.to_mesh(skirt.data)
    bm.free()
    skirt.data.materials.append(body_mat)

    # Top chamfered metallic cap
    bpy.ops.mesh.primitive_cylinder_add(vertices=96, radius=radius * 0.86, depth=0.12, location=(0, 0, height + 0.02))
    cap = bpy.context.active_object
    cap.name = "KnobCap"
    cap.parent = root
    bevel = cap.modifiers.new("Chamfer", "BEVEL")
    bevel.width = 0.045
    bevel.segments = 4
    cap.data.materials.append(body_mat)

    # Machined bright chamfer collar
    bpy.ops.mesh.primitive_torus_add(major_radius=radius * 0.84, minor_radius=0.018, major_segments=96, minor_segments=16, location=(0, 0, height + 0.06))
    collar = bpy.context.active_object
    collar.parent = root
    collar.data.materials.append(rim_mat)

    # Glowing emerald pointer bar (pointing +Y at 0 deg)
    bar_len = radius * (0.44 if is_master else 0.50)
    bar_w = 0.075 if is_master else 0.085
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, radius * 0.44, height + 0.085))
    ptr = bpy.context.active_object
    ptr.scale = (bar_w, bar_len, 0.03)
    ptr.parent = root
    ptr.data.materials.append(led_mat)

    # Master monitor wheel recessed finger dimple
    if is_master:
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.18, location=(0.0, -radius * 0.38, height + 0.14))
        dimple = bpy.context.active_object
        dimple.parent = root
        bool_mod = cap.modifiers.new("FingerDimple", "BOOLEAN")
        bool_mod.operation = "DIFFERENCE"
        bool_mod.object = dimple
        dimple.hide_render = True
        dimple.hide_viewport = True

    return root


def stitch_vertical_strip(frame_paths, out_path, frame_w, frame_h):
    """Stitch PNG frames into one vertical filmstrip using Blender's native Image API."""
    total_h = frame_h * len(frame_paths)
    strip = bpy.data.images.new("Filmstrip", width=frame_w, height=total_h, alpha=True)
    # Blender pixel buffers are bottom-to-top; top frame = frame 0
    buf = [0.0] * (frame_w * total_h * 4)
    stride = frame_w * frame_h * 4
    n = len(frame_paths)
    for idx, fpath in enumerate(frame_paths):
        img = bpy.data.images.load(str(fpath))
        px = list(img.pixels)
        # Place frame 0 at the top of the image (highest Y in Blender buffer)
        dest_row_block = (n - 1 - idx) * stride
        buf[dest_row_block : dest_row_block + stride] = px
        bpy.data.images.remove(img)
    strip.pixels.foreach_set(buf)
    strip.filepath_raw = str(out_path)
    strip.file_format = "PNG"
    strip.save()
    bpy.data.images.remove(strip)


def render_knob_filmstrip(filename, size_px, is_master):
    clear_scene()
    configure_cycles(size_px, size_px, samples=36)
    setup_studio_lighting(ortho_scale=2.55)
    root = build_knurled_knob(is_master=is_master)

    frame_paths = []
    for i in range(NUM_FRAMES):
        t = i / float(NUM_FRAMES - 1)
        deg = ANGLE_START_DEG + t * (ANGLE_END_DEG - ANGLE_START_DEG)
        root.rotation_euler = (0.0, 0.0, math.radians(deg))
        fpath = TMP_DIR / f"{filename}_{i:03d}.png"
        bpy.context.scene.render.filepath = str(fpath)
        bpy.ops.render.render(write_still=True)
        frame_paths.append(fpath)

    out_path = OUT_DIR / filename
    stitch_vertical_strip(frame_paths, out_path, size_px, size_px)
    for fp in frame_paths:
        try:
            fp.unlink()
        except OSError:
            pass
    print(f"[SkellyBlender] Rendered {out_path} ({NUM_FRAMES} frames @ {size_px}x{size_px})")


def render_fader_cap():
    clear_scene()
    configure_cycles(96, 144, samples=64)
    setup_studio_lighting(ortho_scale=2.2)

    alu_mat = make_anodized_metal_mat("FaderBrushedAlu", (0.42, 0.47, 0.51), metallic=0.95, roughness=0.22, bump_strength=0.03)
    trough_mat = make_anodized_metal_mat("FaderTrough", (0.02, 0.025, 0.03), metallic=0.5, roughness=0.55)
    led_mat = make_emerald_led_mat("FaderEmeraldLine", strength=3.2)

    # Sculpted studio fader cap body
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, 0.28))
    cap = bpy.context.active_object
    cap.scale = (0.58, 0.92, 0.28)
    bpy.ops.object.transform_apply(scale=True)
    bev = cap.modifiers.new("Bevel", "BEVEL")
    bev.width = 0.05
    bev.segments = 4
    cap.data.materials.append(alu_mat)

    # Concave finger scoop carved across center
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.42, depth=1.2, location=(0.0, 0.0, 0.88), rotation=(0.0, math.radians(90), 0.0))
    scoop = bpy.context.active_object
    b_mod = cap.modifiers.new("Scoop", "BOOLEAN")
    b_mod.operation = "DIFFERENCE"
    b_mod.object = scoop
    scoop.hide_render = True
    scoop.hide_viewport = True

    # Center recessed dark ridge + emerald indicator stripe
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, 0.46))
    trough = bpy.context.active_object
    trough.scale = (0.54, 0.11, 0.03)
    trough.data.materials.append(trough_mat)

    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, 0.48))
    stripe = bpy.context.active_object
    stripe.scale = (0.50, 0.035, 0.02)
    stripe.data.materials.append(led_mat)

    out_path = OUT_DIR / "fader_cap.png"
    bpy.context.scene.render.filepath = str(out_path)
    bpy.ops.render.render(write_still=True)
    print(f"[SkellyBlender] Rendered {out_path}")


def render_hex_screw():
    clear_scene()
    configure_cycles(64, 64, samples=48)
    setup_studio_lighting(ortho_scale=1.6)
    mat = make_anodized_metal_mat("BlackOxideScrew", (0.045, 0.052, 0.058), metallic=0.92, roughness=0.30)

    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.58, depth=0.14, location=(0, 0, 0.07))
    head = bpy.context.active_object
    bev = head.modifiers.new("Bevel", "BEVEL")
    bev.width = 0.03
    bev.segments = 3
    head.data.materials.append(mat)

    bpy.ops.mesh.primitive_cylinder_add(vertices=6, radius=0.26, depth=0.22, location=(0, 0, 0.14))
    hex_cut = bpy.context.active_object
    bm = head.modifiers.new("HexSocket", "BOOLEAN")
    bm.operation = "DIFFERENCE"
    bm.object = hex_cut
    hex_cut.hide_render = True
    hex_cut.hide_viewport = True

    out_path = OUT_DIR / "screw_hex.png"
    bpy.context.scene.render.filepath = str(out_path)
    bpy.ops.render.render(write_still=True)
    print(f"[SkellyBlender] Rendered {out_path}")


def render_chassis_tile():
    clear_scene()
    configure_cycles(512, 512, samples=32)
    setup_studio_lighting(ortho_scale=2.0)
    bpy.context.scene.render.film_transparent = False
    mat = make_anodized_metal_mat("ChassisBrushed", (0.016, 0.020, 0.024), metallic=0.88, roughness=0.38, bump_strength=0.09)
    bpy.ops.mesh.primitive_plane_add(size=4.0, location=(0, 0, 0.02))
    plate = bpy.context.active_object
    plate.data.materials.append(mat)

    out_path = OUT_DIR / "chassis_grain_tile.png"
    bpy.context.scene.render.filepath = str(out_path)
    bpy.ops.render.render(write_still=True)
    print(f"[SkellyBlender] Rendered {out_path}")


if __name__ == "__main__":
    print("[SkellyBlender] Starting Skelly Console V6.0 hardware render...")
    render_knob_filmstrip("knob_preamp_128.png", 128, is_master=False)
    render_knob_filmstrip("knob_master_128.png", 192, is_master=True)
    render_fader_cap()
    render_hex_screw()
    render_chassis_tile()
    try:
        TMP_DIR.rmdir()
    except OSError:
        pass
    print(f"[SkellyBlender] Done! Assets written to: {OUT_DIR}")
