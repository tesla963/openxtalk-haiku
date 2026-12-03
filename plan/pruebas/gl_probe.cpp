// Sonda GL para Haiku - Lisa 2026-12-03
// Objetivo: leer la version REAL de OpenGL en ejecucion (no la de las cabeceras).
#include <Application.h>
#include <Window.h>
#include <GLView.h>
#include <GL/gl.h>
#include <cstdio>
#include <cstring>

class ProbeWindow : public BWindow {
public:
	ProbeWindow()
		: BWindow(BRect(60, 60, 380, 280), "glprobe", B_TITLED_WINDOW, 0) {
		BGLView* view = new BGLView(Bounds(), "glview", B_FOLLOW_ALL,
			B_WILL_DRAW, BGL_RGB | BGL_DOUBLE | BGL_DEPTH);
		AddChild(view);
	}
	bool QuitRequested() { return true; }
};

int main() {
	BApplication app("application/x-vnd.lisa-glprobe");
	ProbeWindow* w = new ProbeWindow();
	w->Lock();
	w->Show();
	BGLView* v = (BGLView*)w->FindView("glview");
	if (!v) { printf("NO_GLVIEW\n"); return 1; }
	v->LockGL();

	const char* ver = (const char*)glGetString(GL_VERSION);
	const char* ren = (const char*)glGetString(GL_RENDERER);
	const char* sl  = (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION);
	printf("GL_VERSION=%s\n", ver ? ver : "(null)");
	printf("GL_RENDERER=%s\n", ren ? ren : "(null)");
	printf("GLSL=%s\n", sl ? sl : "(null)");

	GLint major = -1, minor = -1;
	glGetIntegerv(GL_MAJOR_VERSION, &major);
	glGetIntegerv(GL_MINOR_VERSION, &minor);
	printf("GL_CONTEXT=%d.%d\n", (int)major, (int)minor);

	GLint maxTex = 0, maxRB = 0;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTex);
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRB);
	printf("GL_MAX_TEXTURE_SIZE=%d\n", (int)maxTex);
	printf("GL_MAX_RENDERBUFFER_SIZE=%d\n", (int)maxRB);

	// extensiones clave para Blender 4.x
	const char* ext = (const char*)glGetString(GL_EXTENSIONS);
	if (ext) {
		int n = 0;
		for (const char* p = ext; *p; ++p) if (*p == ' ') ++n;
		printf("GL_EXTENSION_COUNT=%d\n", n + 1);
		printf("EXT_framebuffer_object=%d\n", strstr(ext, "GL_ARB_framebuffer_object") != 0);
		printf("EXT_texture_storage=%d\n", strstr(ext, "GL_ARB_texture_storage") != 0);
		printf("EXT_compute_shader=%d\n", strstr(ext, "GL_ARB_compute_shader") != 0);
		printf("EXT_draw_instanced=%d\n", strstr(ext, "GL_ARB_draw_instanced") != 0);
	} else {
		printf("GL_EXTENSIONS=(null)\n");
	}

	v->UnlockGL();
	w->Unlock();
	printf("PROBE_DONE\n");
	return 0;
}
