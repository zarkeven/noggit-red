#version 410 core

layout (location = 0) in vec3 position;
layout (location = 1) in vec4 instance_pos_radius;
layout (location = 2) in vec4 instance_color;

uniform mat4 model_view_projection;

out vec4 v_color;

void main()
{
  vec3 world = position * instance_pos_radius.w + instance_pos_radius.xyz;
  gl_Position = model_view_projection * vec4(world, 1.0);
  v_color = instance_color;
}
