# Assist GLFW

Assist GLFW owns windows, input and the graphical application loop used below higher-level ASSIST interfaces.

## Modules

- **`assist_glfw`** provides window lifecycle, input and rendering-loop integration.
- **`assist_ast_glfw`** makes GLFW application configuration persistent.
- **`assist_pylib_glfw`** exposes the windowing layer to Python.

Most projects use these modules indirectly through Assist GUI or another graphical host.
