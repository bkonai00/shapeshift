/*
Advanced Visual Masks for OBS Studio
Copyright (C) 2026 XdCast

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "visual-mask-filter.h"
#include "plugin-support.h"

#include <graphics/image-file.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>
#include <util/dstr.h>
#include <util/platform.h>

#include <math.h>
#include <string.h>
#include <sys/stat.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#if LIBOBS_API_VER >= MAKE_SEMANTIC_VERSION(33, 0, 0)
typedef gs_image_file_ex_t visual_mask_image_t;
#define vm_image_init(img, path) gs_image_file_ex_init((img), (path), GS_IMAGE_ALPHA_STRAIGHT)
#define vm_image_free(img) gs_image_file_ex_free((img))
#define vm_image_init_texture(img) gs_image_file_ex_init_texture((img))
#define vm_image_tick(img, dt) gs_image_file_ex_tick((img), (dt))
#define vm_image_update_texture(img) gs_image_file_ex_update_texture((img))
#else
typedef gs_image_file4_t visual_mask_image_t;
#define vm_image_init(img, path) gs_image_file4_init((img), (path), GS_IMAGE_ALPHA_STRAIGHT)
#define vm_image_free(img) gs_image_file4_free((img))
#define vm_image_init_texture(img) gs_image_file4_init_texture((img))
#define vm_image_tick(img, dt) gs_image_file4_tick((img), (dt))
#define vm_image_update_texture(img) gs_image_file4_update_texture((img))
#endif

enum visual_mask_shape {
	MASK_SHAPE_ROUNDED_RECT = 0,
	MASK_SHAPE_CIRCLE = 1,
	MASK_SHAPE_DIAGONAL = 2,
	MASK_SHAPE_POLYGON = 3,
	MASK_SHAPE_ARCH = 4,
	MASK_SHAPE_HEART = 5,
	MASK_SHAPE_SQUIRCLE = 6,
	MASK_SHAPE_IMAGE = 7,
};

enum visual_mask_border_align {
	BORDER_ALIGN_INNER = 0,
	BORDER_ALIGN_CENTER = 1,
	BORDER_ALIGN_OUTER = 2,
};

enum visual_mask_image_fit {
	IMAGE_FIT_STRETCH = 0,
	IMAGE_FIT_CONTAIN = 1,
	IMAGE_FIT_COVER = 2,
};

enum visual_mask_image_channel {
	IMAGE_CHAN_ALPHA = 0,
	IMAGE_CHAN_LUMA = 1,
	IMAGE_CHAN_RED = 2,
	IMAGE_CHAN_GREEN = 3,
	IMAGE_CHAN_BLUE = 4,
};

#define SETTING_SHAPE              "shape_type"
#define SETTING_CENTER_X           "center_x"
#define SETTING_CENTER_Y           "center_y"
#define SETTING_WIDTH_PCT          "width_pct"
#define SETTING_HEIGHT_PCT         "height_pct"
#define SETTING_LOCK_ASPECT        "lock_aspect"
#define SETTING_ROTATION           "rotation_deg"

#define SETTING_CORNER_INDIVIDUAL  "corner_individual"
#define SETTING_CORNER_RADIUS      "corner_radius"
#define SETTING_CORNER_TL          "corner_tl"
#define SETTING_CORNER_TR          "corner_tr"
#define SETTING_CORNER_BR          "corner_br"
#define SETTING_CORNER_BL          "corner_bl"

#define SETTING_DIAGONAL_STRIP     "diagonal_strip"
#define SETTING_DIAGONAL_WIDTH     "diagonal_width_pct"

#define SETTING_POLYGON_SIDES      "polygon_sides"
#define SETTING_STAR_MODE          "star_mode"
#define SETTING_STAR_INNER         "star_inner_ratio"
#define SETTING_SHAPE_ROUNDNESS    "shape_roundness"
#define SETTING_SQUIRCLE_POWER     "squircle_power"

#define SETTING_IMAGE_PATH         "image_path"
#define SETTING_IMAGE_FIT          "image_fit"
#define SETTING_IMAGE_CHANNEL      "image_channel"
#define SETTING_IMAGE_SCALE        "image_scale"
#define SETTING_IMAGE_THRESHOLD    "image_threshold"

#define SETTING_FEATHER            "feather"
#define SETTING_INVERT             "invert_mask"
#define SETTING_OUTSIDE_OPACITY    "outside_opacity"

#define SETTING_BORDER_ENABLED     "border_enabled"
#define SETTING_BORDER_WIDTH       "border_width"
#define SETTING_BORDER_ALIGN       "border_align"
#define SETTING_BORDER_COLOR       "border_color"

#define IMAGE_EXTENSIONS " (*.png *.jpg *.jpeg *.tga *.bmp *.gif *.webp)"

struct visual_mask_filter {
	obs_source_t *context;
	gs_effect_t *effect;

	/* Cached shader parameters */
	gs_eparam_t *param_source_size;
	gs_eparam_t *param_center_px;
	gs_eparam_t *param_half_size_px;
	gs_eparam_t *param_angle_sincos;
	gs_eparam_t *param_shape_type;
	gs_eparam_t *param_corner_radii;
	gs_eparam_t *param_feather;
	gs_eparam_t *param_invert_mask;
	gs_eparam_t *param_outside_opacity;
	gs_eparam_t *param_polygon_sides;
	gs_eparam_t *param_star_inner_ratio;
	gs_eparam_t *param_shape_roundness;
	gs_eparam_t *param_diagonal_strip;
	gs_eparam_t *param_diagonal_width;
	gs_eparam_t *param_squircle_power;
	gs_eparam_t *param_border_enabled;
	gs_eparam_t *param_border_width;
	gs_eparam_t *param_border_align;
	gs_eparam_t *param_border_color;
	gs_eparam_t *param_mask_image;
	gs_eparam_t *param_mask_uv_scale;
	gs_eparam_t *param_mask_uv_offset;
	gs_eparam_t *param_mask_channel;
	gs_eparam_t *param_mask_threshold;
	gs_eparam_t *param_mask_has_texture;

	/* Parameters */
	int shape_type;
	float center_x;
	float center_y;
	float width_pct;
	float height_pct;
	bool lock_aspect;
	float rotation_deg;

	bool corner_individual;
	float corner_radius;
	float corner_tl;
	float corner_tr;
	float corner_br;
	float corner_bl;

	bool diagonal_strip;
	float diagonal_width_pct;

	float polygon_sides;
	bool star_mode;
	float star_inner_ratio;
	float shape_roundness;
	float squircle_power;

	char *image_path;
	time_t image_timestamp;
	float image_check_elapsed;
	uint64_t last_anim_time;
	visual_mask_image_t mask_image;
	int image_fit;
	int image_channel;
	float image_scale;
	float image_threshold;

	float feather;
	bool invert_mask;
	float outside_opacity;

	bool border_enabled;
	float border_width;
	int border_align;
	struct vec4 border_color;
};

static time_t get_file_mtime(const char *path)
{
	struct stat stats;
	if (!path || !*path)
		return -1;
	if (os_stat(path, &stats) != 0)
		return -1;
	return stats.st_mtime;
}

static void unload_mask_image(struct visual_mask_filter *filter)
{
	obs_enter_graphics();
	vm_image_free(&filter->mask_image);
	obs_leave_graphics();
}

static void load_mask_image(struct visual_mask_filter *filter)
{
	unload_mask_image(filter);

	if (filter->image_path && *filter->image_path) {
		filter->image_timestamp = get_file_mtime(filter->image_path);
		vm_image_init(&filter->mask_image, filter->image_path);
		filter->image_check_elapsed = 0.0f;
		filter->last_anim_time = 0;

		obs_enter_graphics();
		vm_image_init_texture(&filter->mask_image);
		obs_leave_graphics();
	}
}

static void cache_effect_params(struct visual_mask_filter *filter)
{
	gs_effect_t *ef = filter->effect;
	if (!ef)
		return;

	filter->param_source_size = gs_effect_get_param_by_name(ef, "source_size");
	filter->param_center_px = gs_effect_get_param_by_name(ef, "center_px");
	filter->param_half_size_px = gs_effect_get_param_by_name(ef, "half_size_px");
	filter->param_angle_sincos = gs_effect_get_param_by_name(ef, "angle_sincos");
	filter->param_shape_type = gs_effect_get_param_by_name(ef, "shape_type");
	filter->param_corner_radii = gs_effect_get_param_by_name(ef, "corner_radii");
	filter->param_feather = gs_effect_get_param_by_name(ef, "feather");
	filter->param_invert_mask = gs_effect_get_param_by_name(ef, "invert_mask");
	filter->param_outside_opacity = gs_effect_get_param_by_name(ef, "outside_opacity");
	filter->param_polygon_sides = gs_effect_get_param_by_name(ef, "polygon_sides");
	filter->param_star_inner_ratio = gs_effect_get_param_by_name(ef, "star_inner_ratio");
	filter->param_shape_roundness = gs_effect_get_param_by_name(ef, "shape_roundness");
	filter->param_diagonal_strip = gs_effect_get_param_by_name(ef, "diagonal_strip");
	filter->param_diagonal_width = gs_effect_get_param_by_name(ef, "diagonal_width");
	filter->param_squircle_power = gs_effect_get_param_by_name(ef, "squircle_power");
	filter->param_border_enabled = gs_effect_get_param_by_name(ef, "border_enabled");
	filter->param_border_width = gs_effect_get_param_by_name(ef, "border_width");
	filter->param_border_align = gs_effect_get_param_by_name(ef, "border_align");
	filter->param_border_color = gs_effect_get_param_by_name(ef, "border_color");
	filter->param_mask_image = gs_effect_get_param_by_name(ef, "mask_image");
	filter->param_mask_uv_scale = gs_effect_get_param_by_name(ef, "mask_uv_scale");
	filter->param_mask_uv_offset = gs_effect_get_param_by_name(ef, "mask_uv_offset");
	filter->param_mask_channel = gs_effect_get_param_by_name(ef, "mask_channel");
	filter->param_mask_threshold = gs_effect_get_param_by_name(ef, "mask_threshold");
	filter->param_mask_has_texture = gs_effect_get_param_by_name(ef, "mask_has_texture");
}

static const char *visual_mask_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("VisualMaskFilter");
}

static void visual_mask_update(void *data, obs_data_t *settings)
{
	struct visual_mask_filter *filter = data;

	filter->shape_type = (int)obs_data_get_int(settings, SETTING_SHAPE);
	filter->center_x = (float)obs_data_get_double(settings, SETTING_CENTER_X) * 0.01f;
	filter->center_y = (float)obs_data_get_double(settings, SETTING_CENTER_Y) * 0.01f;
	filter->width_pct = (float)obs_data_get_double(settings, SETTING_WIDTH_PCT) * 0.01f;
	filter->height_pct = (float)obs_data_get_double(settings, SETTING_HEIGHT_PCT) * 0.01f;
	filter->lock_aspect = obs_data_get_bool(settings, SETTING_LOCK_ASPECT);
	filter->rotation_deg = (float)obs_data_get_double(settings, SETTING_ROTATION);

	filter->corner_individual = obs_data_get_bool(settings, SETTING_CORNER_INDIVIDUAL);
	filter->corner_radius = (float)obs_data_get_double(settings, SETTING_CORNER_RADIUS);
	filter->corner_tl = (float)obs_data_get_double(settings, SETTING_CORNER_TL);
	filter->corner_tr = (float)obs_data_get_double(settings, SETTING_CORNER_TR);
	filter->corner_br = (float)obs_data_get_double(settings, SETTING_CORNER_BR);
	filter->corner_bl = (float)obs_data_get_double(settings, SETTING_CORNER_BL);

	filter->diagonal_strip = obs_data_get_bool(settings, SETTING_DIAGONAL_STRIP);
	filter->diagonal_width_pct = (float)obs_data_get_double(settings, SETTING_DIAGONAL_WIDTH) * 0.01f;

	filter->polygon_sides = (float)obs_data_get_int(settings, SETTING_POLYGON_SIDES);
	filter->star_mode = obs_data_get_bool(settings, SETTING_STAR_MODE);
	filter->star_inner_ratio = (float)obs_data_get_double(settings, SETTING_STAR_INNER) * 0.01f;
	filter->shape_roundness = (float)obs_data_get_double(settings, SETTING_SHAPE_ROUNDNESS);
	filter->squircle_power = (float)obs_data_get_double(settings, SETTING_SQUIRCLE_POWER);

	filter->image_fit = (int)obs_data_get_int(settings, SETTING_IMAGE_FIT);
	filter->image_channel = (int)obs_data_get_int(settings, SETTING_IMAGE_CHANNEL);
	filter->image_scale = (float)obs_data_get_double(settings, SETTING_IMAGE_SCALE) * 0.01f;
	filter->image_threshold = (float)obs_data_get_double(settings, SETTING_IMAGE_THRESHOLD) * 0.01f;

	filter->feather = (float)obs_data_get_double(settings, SETTING_FEATHER);
	filter->invert_mask = obs_data_get_bool(settings, SETTING_INVERT);
	filter->outside_opacity = (float)obs_data_get_double(settings, SETTING_OUTSIDE_OPACITY) * 0.01f;

	filter->border_enabled = obs_data_get_bool(settings, SETTING_BORDER_ENABLED);
	filter->border_width = (float)obs_data_get_double(settings, SETTING_BORDER_WIDTH);
	filter->border_align = (int)obs_data_get_int(settings, SETTING_BORDER_ALIGN);

	const uint32_t rgba = (uint32_t)obs_data_get_int(settings, SETTING_BORDER_COLOR);
	vec4_from_rgba_srgb(&filter->border_color, rgba);

	const char *new_path = obs_data_get_string(settings, SETTING_IMAGE_PATH);
	const bool path_changed = (!filter->image_path && new_path && *new_path) ||
				  (filter->image_path && (!new_path || strcmp(filter->image_path, new_path) != 0));
	if (path_changed) {
		bfree(filter->image_path);
		filter->image_path = (new_path && *new_path) ? bstrdup(new_path) : NULL;
		load_mask_image(filter);
	}
}

static void *visual_mask_create(obs_data_t *settings, obs_source_t *context)
{
	struct visual_mask_filter *filter = bzalloc(sizeof(struct visual_mask_filter));
	filter->context = context;

	char *effect_path = obs_module_file("effects/visual_mask.effect");
	if (effect_path) {
		obs_enter_graphics();
		filter->effect = gs_effect_create_from_file(effect_path, NULL);
		obs_leave_graphics();
		bfree(effect_path);
	}

	if (!filter->effect) {
		obs_log(LOG_ERROR, "Failed to load effects/visual_mask.effect");
	} else {
		cache_effect_params(filter);
	}

	obs_source_update(context, settings);
	return filter;
}

static void visual_mask_destroy(void *data)
{
	struct visual_mask_filter *filter = data;

	unload_mask_image(filter);
	bfree(filter->image_path);

	obs_enter_graphics();
	gs_effect_destroy(filter->effect);
	obs_leave_graphics();

	bfree(filter);
}

static void visual_mask_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, SETTING_SHAPE, MASK_SHAPE_ROUNDED_RECT);
	obs_data_set_default_double(settings, SETTING_CENTER_X, 50.0);
	obs_data_set_default_double(settings, SETTING_CENTER_Y, 50.0);
	obs_data_set_default_double(settings, SETTING_WIDTH_PCT, 92.0);
	obs_data_set_default_double(settings, SETTING_HEIGHT_PCT, 92.0);
	obs_data_set_default_bool(settings, SETTING_LOCK_ASPECT, false);
	obs_data_set_default_double(settings, SETTING_ROTATION, 0.0);

	obs_data_set_default_bool(settings, SETTING_CORNER_INDIVIDUAL, false);
	obs_data_set_default_double(settings, SETTING_CORNER_RADIUS, 48.0);
	obs_data_set_default_double(settings, SETTING_CORNER_TL, 48.0);
	obs_data_set_default_double(settings, SETTING_CORNER_TR, 48.0);
	obs_data_set_default_double(settings, SETTING_CORNER_BR, 48.0);
	obs_data_set_default_double(settings, SETTING_CORNER_BL, 48.0);

	obs_data_set_default_bool(settings, SETTING_DIAGONAL_STRIP, false);
	obs_data_set_default_double(settings, SETTING_DIAGONAL_WIDTH, 50.0);

	obs_data_set_default_int(settings, SETTING_POLYGON_SIDES, 6);
	obs_data_set_default_bool(settings, SETTING_STAR_MODE, false);
	obs_data_set_default_double(settings, SETTING_STAR_INNER, 50.0);
	obs_data_set_default_double(settings, SETTING_SHAPE_ROUNDNESS, 12.0);
	obs_data_set_default_double(settings, SETTING_SQUIRCLE_POWER, 3.2);

	obs_data_set_default_int(settings, SETTING_IMAGE_FIT, IMAGE_FIT_CONTAIN);
	obs_data_set_default_int(settings, SETTING_IMAGE_CHANNEL, IMAGE_CHAN_ALPHA);
	obs_data_set_default_double(settings, SETTING_IMAGE_SCALE, 100.0);
	obs_data_set_default_double(settings, SETTING_IMAGE_THRESHOLD, 50.0);

	obs_data_set_default_double(settings, SETTING_FEATHER, 2.0);
	obs_data_set_default_bool(settings, SETTING_INVERT, false);
	obs_data_set_default_double(settings, SETTING_OUTSIDE_OPACITY, 0.0);

	obs_data_set_default_bool(settings, SETTING_BORDER_ENABLED, false);
	obs_data_set_default_double(settings, SETTING_BORDER_WIDTH, 6.0);
	obs_data_set_default_int(settings, SETTING_BORDER_ALIGN, BORDER_ALIGN_INNER);
	obs_data_set_default_int(settings, SETTING_BORDER_COLOR, 0xFFFFFFFF);
}

static void set_prop_visible(obs_properties_t *props, const char *name, bool visible)
{
	obs_property_t *p = obs_properties_get(props, name);
	if (p)
		obs_property_set_visible(p, visible);
}

static bool update_property_visibility(obs_properties_t *props, obs_property_t *property, obs_data_t *settings)
{
	UNUSED_PARAMETER(property);

	const int shape = (int)obs_data_get_int(settings, SETTING_SHAPE);
	const bool lock_aspect = obs_data_get_bool(settings, SETTING_LOCK_ASPECT);
	const bool indiv_corners = obs_data_get_bool(settings, SETTING_CORNER_INDIVIDUAL);
	const bool diag_strip = obs_data_get_bool(settings, SETTING_DIAGONAL_STRIP);
	const bool star_mode = obs_data_get_bool(settings, SETTING_STAR_MODE);
	const bool border_enabled = obs_data_get_bool(settings, SETTING_BORDER_ENABLED);

	const bool is_rect = (shape == MASK_SHAPE_ROUNDED_RECT);
	const bool is_circle = (shape == MASK_SHAPE_CIRCLE);
	const bool is_diag = (shape == MASK_SHAPE_DIAGONAL);
	const bool is_poly = (shape == MASK_SHAPE_POLYGON);
	const bool is_arch = (shape == MASK_SHAPE_ARCH);
	const bool is_heart = (shape == MASK_SHAPE_HEART);
	const bool is_squircle = (shape == MASK_SHAPE_SQUIRCLE);
	const bool is_image = (shape == MASK_SHAPE_IMAGE);

	const bool uses_box_size = is_rect || is_circle || is_poly || is_arch || is_heart || is_squircle;
	const bool supports_lock = is_circle || is_poly || is_heart || is_squircle;

	set_prop_visible(props, SETTING_WIDTH_PCT, uses_box_size);
	set_prop_visible(props, SETTING_LOCK_ASPECT, supports_lock);
	set_prop_visible(props, SETTING_HEIGHT_PCT, uses_box_size && !(supports_lock && lock_aspect));

	set_prop_visible(props, SETTING_CORNER_INDIVIDUAL, is_rect);
	set_prop_visible(props, SETTING_CORNER_RADIUS, is_rect && !indiv_corners);
	set_prop_visible(props, SETTING_CORNER_TL, is_rect && indiv_corners);
	set_prop_visible(props, SETTING_CORNER_TR, is_rect && indiv_corners);
	set_prop_visible(props, SETTING_CORNER_BR, is_rect && indiv_corners);
	set_prop_visible(props, SETTING_CORNER_BL, is_rect && indiv_corners);

	set_prop_visible(props, SETTING_DIAGONAL_STRIP, is_diag);
	set_prop_visible(props, SETTING_DIAGONAL_WIDTH, is_diag && diag_strip);

	set_prop_visible(props, SETTING_POLYGON_SIDES, is_poly);
	set_prop_visible(props, SETTING_STAR_MODE, is_poly);
	set_prop_visible(props, SETTING_STAR_INNER, is_poly && star_mode);
	set_prop_visible(props, SETTING_SHAPE_ROUNDNESS, is_poly || is_arch);
	set_prop_visible(props, SETTING_SQUIRCLE_POWER, is_squircle);

	set_prop_visible(props, SETTING_IMAGE_PATH, is_image);
	set_prop_visible(props, SETTING_IMAGE_FIT, is_image);
	set_prop_visible(props, SETTING_IMAGE_CHANNEL, is_image);
	set_prop_visible(props, SETTING_IMAGE_SCALE, is_image);
	set_prop_visible(props, SETTING_IMAGE_THRESHOLD, is_image);

	set_prop_visible(props, SETTING_BORDER_WIDTH, border_enabled);
	set_prop_visible(props, SETTING_BORDER_ALIGN, border_enabled);
	set_prop_visible(props, SETTING_BORDER_COLOR, border_enabled);

	return true;
}

static obs_properties_t *visual_mask_properties(void *data)
{
	UNUSED_PARAMETER(data);

	obs_properties_t *props = obs_properties_create();
	obs_property_t *p;

	/* Shape selector */
	p = obs_properties_add_list(props, SETTING_SHAPE, obs_module_text("Shape"), OBS_COMBO_TYPE_LIST,
				    OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("Shape.RoundedRect"), MASK_SHAPE_ROUNDED_RECT);
	obs_property_list_add_int(p, obs_module_text("Shape.Circle"), MASK_SHAPE_CIRCLE);
	obs_property_list_add_int(p, obs_module_text("Shape.Diagonal"), MASK_SHAPE_DIAGONAL);
	obs_property_list_add_int(p, obs_module_text("Shape.Polygon"), MASK_SHAPE_POLYGON);
	obs_property_list_add_int(p, obs_module_text("Shape.Arch"), MASK_SHAPE_ARCH);
	obs_property_list_add_int(p, obs_module_text("Shape.Heart"), MASK_SHAPE_HEART);
	obs_property_list_add_int(p, obs_module_text("Shape.Squircle"), MASK_SHAPE_SQUIRCLE);
	obs_property_list_add_int(p, obs_module_text("Shape.Image"), MASK_SHAPE_IMAGE);
	obs_property_set_modified_callback(p, update_property_visibility);

	/* Geometry / transform */
	obs_properties_add_float_slider(props, SETTING_CENTER_X, obs_module_text("CenterX"), -50.0, 150.0, 0.25);
	obs_properties_add_float_slider(props, SETTING_CENTER_Y, obs_module_text("CenterY"), -50.0, 150.0, 0.25);
	obs_properties_add_float_slider(props, SETTING_WIDTH_PCT, obs_module_text("WidthPct"), 1.0, 200.0, 0.25);
	obs_properties_add_float_slider(props, SETTING_HEIGHT_PCT, obs_module_text("HeightPct"), 1.0, 200.0, 0.25);

	p = obs_properties_add_bool(props, SETTING_LOCK_ASPECT, obs_module_text("LockAspect"));
	obs_property_set_modified_callback(p, update_property_visibility);

	obs_properties_add_float_slider(props, SETTING_ROTATION, obs_module_text("Rotation"), -180.0, 180.0, 0.5);

	/* Rounded rectangle corners */
	p = obs_properties_add_bool(props, SETTING_CORNER_INDIVIDUAL, obs_module_text("IndividualCorners"));
	obs_property_set_modified_callback(p, update_property_visibility);

	obs_properties_add_float_slider(props, SETTING_CORNER_RADIUS, obs_module_text("CornerRadius"), 0.0, 600.0, 1.0);
	obs_properties_add_float_slider(props, SETTING_CORNER_TL, obs_module_text("CornerTL"), 0.0, 600.0, 1.0);
	obs_properties_add_float_slider(props, SETTING_CORNER_TR, obs_module_text("CornerTR"), 0.0, 600.0, 1.0);
	obs_properties_add_float_slider(props, SETTING_CORNER_BR, obs_module_text("CornerBR"), 0.0, 600.0, 1.0);
	obs_properties_add_float_slider(props, SETTING_CORNER_BL, obs_module_text("CornerBL"), 0.0, 600.0, 1.0);

	/* Diagonal cut */
	p = obs_properties_add_bool(props, SETTING_DIAGONAL_STRIP, obs_module_text("DiagonalStrip"));
	obs_property_set_modified_callback(p, update_property_visibility);
	obs_properties_add_float_slider(props, SETTING_DIAGONAL_WIDTH, obs_module_text("DiagonalWidth"), 2.0, 150.0,
					0.5);

	/* Polygon / Star / Arch / Squircle */
	obs_properties_add_int_slider(props, SETTING_POLYGON_SIDES, obs_module_text("PolygonSides"), 3, 12, 1);

	p = obs_properties_add_bool(props, SETTING_STAR_MODE, obs_module_text("StarMode"));
	obs_property_set_modified_callback(p, update_property_visibility);

	obs_properties_add_float_slider(props, SETTING_STAR_INNER, obs_module_text("StarInnerRatio"), 15.0, 100.0, 0.5);
	obs_properties_add_float_slider(props, SETTING_SHAPE_ROUNDNESS, obs_module_text("ShapeRoundness"), 0.0, 200.0,
					1.0);
	obs_properties_add_float_slider(props, SETTING_SQUIRCLE_POWER, obs_module_text("SquirclePower"), 1.5, 8.0, 0.05);

	/* Image mask */
	struct dstr filter_str = {0};
	dstr_copy(&filter_str, obs_module_text("BrowsePath.Images"));
	dstr_cat(&filter_str, IMAGE_EXTENSIONS ";;");
	dstr_cat(&filter_str, obs_module_text("BrowsePath.AllFiles"));
	dstr_cat(&filter_str, " (*.*)");
	obs_properties_add_path(props, SETTING_IMAGE_PATH, obs_module_text("ImagePath"), OBS_PATH_FILE, filter_str.array,
				NULL);
	dstr_free(&filter_str);

	p = obs_properties_add_list(props, SETTING_IMAGE_FIT, obs_module_text("ImageFit"), OBS_COMBO_TYPE_LIST,
				    OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("ImageFit.Stretch"), IMAGE_FIT_STRETCH);
	obs_property_list_add_int(p, obs_module_text("ImageFit.Contain"), IMAGE_FIT_CONTAIN);
	obs_property_list_add_int(p, obs_module_text("ImageFit.Cover"), IMAGE_FIT_COVER);

	p = obs_properties_add_list(props, SETTING_IMAGE_CHANNEL, obs_module_text("ImageChannel"), OBS_COMBO_TYPE_LIST,
				    OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("ImageChannel.Alpha"), IMAGE_CHAN_ALPHA);
	obs_property_list_add_int(p, obs_module_text("ImageChannel.Luma"), IMAGE_CHAN_LUMA);
	obs_property_list_add_int(p, obs_module_text("ImageChannel.Red"), IMAGE_CHAN_RED);
	obs_property_list_add_int(p, obs_module_text("ImageChannel.Green"), IMAGE_CHAN_GREEN);
	obs_property_list_add_int(p, obs_module_text("ImageChannel.Blue"), IMAGE_CHAN_BLUE);

	obs_properties_add_float_slider(props, SETTING_IMAGE_SCALE, obs_module_text("ImageScale"), 10.0, 300.0, 0.5);
	obs_properties_add_float_slider(props, SETTING_IMAGE_THRESHOLD, obs_module_text("ImageThreshold"), 1.0, 99.0,
					0.5);

	/* Edge & blending */
	obs_properties_add_float_slider(props, SETTING_FEATHER, obs_module_text("Feather"), 0.0, 150.0, 0.5);
	obs_properties_add_bool(props, SETTING_INVERT, obs_module_text("InvertMask"));
	obs_properties_add_float_slider(props, SETTING_OUTSIDE_OPACITY, obs_module_text("OutsideOpacity"), 0.0, 100.0,
					0.5);

	/* Border / frame */
	p = obs_properties_add_bool(props, SETTING_BORDER_ENABLED, obs_module_text("BorderEnabled"));
	obs_property_set_modified_callback(p, update_property_visibility);

	obs_properties_add_float_slider(props, SETTING_BORDER_WIDTH, obs_module_text("BorderWidth"), 0.5, 60.0, 0.5);

	p = obs_properties_add_list(props, SETTING_BORDER_ALIGN, obs_module_text("BorderAlign"), OBS_COMBO_TYPE_LIST,
				    OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(p, obs_module_text("BorderAlign.Inner"), BORDER_ALIGN_INNER);
	obs_property_list_add_int(p, obs_module_text("BorderAlign.Center"), BORDER_ALIGN_CENTER);
	obs_property_list_add_int(p, obs_module_text("BorderAlign.Outer"), BORDER_ALIGN_OUTER);

	obs_properties_add_color_alpha(props, SETTING_BORDER_COLOR, obs_module_text("BorderColor"));

	return props;
}

static void visual_mask_tick(void *data, float seconds)
{
	struct visual_mask_filter *filter = data;

	if (filter->shape_type != MASK_SHAPE_IMAGE || !filter->image_path || !*filter->image_path)
		return;

	filter->image_check_elapsed += seconds;
	if (filter->image_check_elapsed >= 1.0f) {
		filter->image_check_elapsed = 0.0f;
		const time_t mtime = get_file_mtime(filter->image_path);
		if (mtime != filter->image_timestamp) {
			load_mask_image(filter);
		}
	}

	if (filter->mask_image.is_animated_gif) {
		const uint64_t cur_time = obs_get_video_frame_time();
		if (!filter->last_anim_time)
			filter->last_anim_time = cur_time;

		vm_image_tick(&filter->mask_image, cur_time - filter->last_anim_time);
		obs_enter_graphics();
		vm_image_update_texture(&filter->mask_image);
		obs_leave_graphics();

		filter->last_anim_time = cur_time;
	}
}

static void visual_mask_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);

	struct visual_mask_filter *filter = data;
	obs_source_t *target = obs_filter_get_target(filter->context);

	if (!target || !filter->effect) {
		obs_source_skip_video_filter(filter->context);
		return;
	}

	const uint32_t width = obs_source_get_base_width(target);
	const uint32_t height = obs_source_get_base_height(target);
	if (width == 0 || height == 0) {
		obs_source_skip_video_filter(filter->context);
		return;
	}

	const enum gs_color_space preferred_spaces[] = {
		GS_CS_SRGB,
		GS_CS_SRGB_16F,
		GS_CS_709_EXTENDED,
	};

	const enum gs_color_space source_space =
		obs_source_get_color_space(target, OBS_COUNTOF(preferred_spaces), preferred_spaces);
	if (source_space == GS_CS_709_EXTENDED) {
		obs_source_skip_video_filter(filter->context);
		return;
	}

	const enum gs_color_format format = gs_get_format_from_space(source_space);
	if (!obs_source_process_filter_begin_with_color_space(filter->context, format, source_space,
							      OBS_ALLOW_DIRECT_RENDERING)) {
		return;
	}

	const float w_f = (float)width;
	const float h_f = (float)height;

	struct vec2 source_size = {w_f, h_f};
	struct vec2 center_px = {filter->center_x * w_f, filter->center_y * h_f};

	float box_w = filter->width_pct * w_f;
	float box_h = filter->height_pct * h_f;
	if (filter->lock_aspect &&
	    (filter->shape_type == MASK_SHAPE_CIRCLE || filter->shape_type == MASK_SHAPE_POLYGON ||
	     filter->shape_type == MASK_SHAPE_HEART || filter->shape_type == MASK_SHAPE_SQUIRCLE)) {
		const float min_dim = (w_f < h_f) ? w_f : h_f;
		const float uniform_size = filter->width_pct * min_dim;
		box_w = uniform_size;
		box_h = uniform_size;
	}
	struct vec2 half_size_px = {box_w * 0.5f, box_h * 0.5f};

	const float rad = filter->rotation_deg * (float)(M_PI / 180.0);
	struct vec2 angle_sincos = {sinf(rad), cosf(rad)};

	struct vec4 corner_radii;
	if (filter->corner_individual) {
		vec4_set(&corner_radii, filter->corner_tl, filter->corner_tr, filter->corner_br, filter->corner_bl);
	} else {
		vec4_set(&corner_radii, filter->corner_radius, filter->corner_radius, filter->corner_radius,
			 filter->corner_radius);
	}

	const float inner_ratio = filter->star_mode ? filter->star_inner_ratio : 1.0f;
	const float min_src_dim = (w_f < h_f) ? w_f : h_f;
	const float diag_width_px = filter->diagonal_width_pct * min_src_dim;

	if (filter->param_source_size)
		gs_effect_set_vec2(filter->param_source_size, &source_size);
	if (filter->param_center_px)
		gs_effect_set_vec2(filter->param_center_px, &center_px);
	if (filter->param_half_size_px)
		gs_effect_set_vec2(filter->param_half_size_px, &half_size_px);
	if (filter->param_angle_sincos)
		gs_effect_set_vec2(filter->param_angle_sincos, &angle_sincos);
	if (filter->param_shape_type)
		gs_effect_set_int(filter->param_shape_type, filter->shape_type);
	if (filter->param_corner_radii)
		gs_effect_set_vec4(filter->param_corner_radii, &corner_radii);
	if (filter->param_feather)
		gs_effect_set_float(filter->param_feather, filter->feather);
	if (filter->param_invert_mask)
		gs_effect_set_float(filter->param_invert_mask, filter->invert_mask ? 1.0f : 0.0f);
	if (filter->param_outside_opacity)
		gs_effect_set_float(filter->param_outside_opacity, filter->outside_opacity);
	if (filter->param_polygon_sides)
		gs_effect_set_float(filter->param_polygon_sides, filter->polygon_sides);
	if (filter->param_star_inner_ratio)
		gs_effect_set_float(filter->param_star_inner_ratio, inner_ratio);
	if (filter->param_shape_roundness)
		gs_effect_set_float(filter->param_shape_roundness, filter->shape_roundness);
	if (filter->param_diagonal_strip)
		gs_effect_set_float(filter->param_diagonal_strip, filter->diagonal_strip ? 1.0f : 0.0f);
	if (filter->param_diagonal_width)
		gs_effect_set_float(filter->param_diagonal_width, diag_width_px);
	if (filter->param_squircle_power)
		gs_effect_set_float(filter->param_squircle_power, filter->squircle_power);
	if (filter->param_border_enabled)
		gs_effect_set_float(filter->param_border_enabled, filter->border_enabled ? 1.0f : 0.0f);
	if (filter->param_border_width)
		gs_effect_set_float(filter->param_border_width, filter->border_width);
	if (filter->param_border_align)
		gs_effect_set_int(filter->param_border_align, filter->border_align);
	if (filter->param_border_color)
		gs_effect_set_vec4(filter->param_border_color, &filter->border_color);

	const char *tech_name = "DrawSDF";

	if (filter->shape_type == MASK_SHAPE_IMAGE) {
		tech_name = "DrawImage";
		gs_texture_t *mtex = filter->mask_image.texture;
		const bool has_tex = (mtex != NULL);

		struct vec2 uv_scale = {1.0f / w_f, 1.0f / h_f};
		struct vec2 uv_offset = {0.0f, 0.0f};

		if (has_tex) {
			const float mw = (float)gs_texture_get_width(mtex);
			const float mh = (float)gs_texture_get_height(mtex);
			const float src_aspect = w_f / h_f;
			const float mask_aspect = (mh > 0.0f) ? (mw / mh) : 1.0f;

			float fit_w = w_f;
			float fit_h = h_f;

			if (filter->image_fit == IMAGE_FIT_CONTAIN) {
				if (src_aspect > mask_aspect) {
					fit_h = h_f;
					fit_w = h_f * mask_aspect;
				} else {
					fit_w = w_f;
					fit_h = w_f / mask_aspect;
				}
			} else if (filter->image_fit == IMAGE_FIT_COVER) {
				if (src_aspect > mask_aspect) {
					fit_w = w_f;
					fit_h = w_f / mask_aspect;
				} else {
					fit_h = h_f;
					fit_w = h_f * mask_aspect;
				}
			}

			const float scale = (filter->image_scale > 0.05f) ? filter->image_scale : 0.05f;
			uv_scale.x = 1.0f / (fit_w * scale);
			uv_scale.y = 1.0f / (fit_h * scale);

			if (filter->param_mask_image)
				gs_effect_set_texture_srgb(filter->param_mask_image, mtex);
		}

		if (filter->param_mask_uv_scale)
			gs_effect_set_vec2(filter->param_mask_uv_scale, &uv_scale);
		if (filter->param_mask_uv_offset)
			gs_effect_set_vec2(filter->param_mask_uv_offset, &uv_offset);
		if (filter->param_mask_channel)
			gs_effect_set_int(filter->param_mask_channel, filter->image_channel);
		if (filter->param_mask_threshold)
			gs_effect_set_float(filter->param_mask_threshold, filter->image_threshold);
		if (filter->param_mask_has_texture)
			gs_effect_set_float(filter->param_mask_has_texture, has_tex ? 1.0f : 0.0f);
	}

	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);

	obs_source_process_filter_tech_end(filter->context, filter->effect, 0, 0, tech_name);

	gs_blend_state_pop();
}

static enum gs_color_space visual_mask_get_color_space(void *data, size_t count,
						       const enum gs_color_space *preferred_spaces)
{
	UNUSED_PARAMETER(count);
	UNUSED_PARAMETER(preferred_spaces);

	const enum gs_color_space potential_spaces[] = {
		GS_CS_SRGB,
		GS_CS_SRGB_16F,
		GS_CS_709_EXTENDED,
	};

	struct visual_mask_filter *filter = data;
	obs_source_t *target = obs_filter_get_target(filter->context);
	if (!target)
		return GS_CS_SRGB;

	return obs_source_get_color_space(target, OBS_COUNTOF(potential_spaces), potential_spaces);
}

static void missing_file_callback(void *src, const char *new_path, void *data)
{
	UNUSED_PARAMETER(data);
	struct visual_mask_filter *filter = src;

	obs_data_t *settings = obs_source_get_settings(filter->context);
	obs_data_set_string(settings, SETTING_IMAGE_PATH, new_path);
	obs_source_update(filter->context, settings);
	obs_data_release(settings);
}

static obs_missing_files_t *visual_mask_missing_files(void *data)
{
	struct visual_mask_filter *filter = data;
	obs_missing_files_t *files = obs_missing_files_create();

	if (filter->shape_type == MASK_SHAPE_IMAGE && filter->image_path && *filter->image_path &&
	    !os_file_exists(filter->image_path)) {
		obs_missing_file_t *file = obs_missing_file_create(filter->image_path, missing_file_callback,
								   OBS_MISSING_FILE_SOURCE, filter->context, NULL);
		obs_missing_files_add_file(files, file);
	}

	return files;
}

struct obs_source_info visual_mask_filter_info = {
	.id = "shapeshift_filter",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB,
	.get_name = visual_mask_get_name,
	.create = visual_mask_create,
	.destroy = visual_mask_destroy,
	.update = visual_mask_update,
	.get_defaults = visual_mask_defaults,
	.get_properties = visual_mask_properties,
	.video_tick = visual_mask_tick,
	.video_render = visual_mask_render,
	.video_get_color_space = visual_mask_get_color_space,
	.missing_files = visual_mask_missing_files,
};
