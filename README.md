# Assist GLFW

Assist GLFW provides windows, input handling and the graphical application loop used by ASSIST desktop tools. It is the platform-facing layer below higher-level ImGui and node-editor interfaces.

The package contains the core GLFW integration together with AST and Python adapters. Applications normally depend on it indirectly through Assist GUI or another visual host.

Use this module when building a custom ASSIST graphical application that needs explicit window lifecycle or input integration.

## License

This public ASSIST module is distributed under the MIT License. GLFW retains its own licence.
