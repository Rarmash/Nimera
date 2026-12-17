#include <nimera/gui.h>

int main(int argc, char **argv)
{
	const char title[] = "Nimera SDK Example";
	struct nimera_gui_window window;
	struct nimera_window_event event;
	int status = 0;

	(void)argc;
	(void)argv;
	if (nimera_gui_window_create(&window, 380U, 120U, title, sizeof(title) - 1ULL,
		NIMERA_WINDOW_CLOSABLE) != 0) return 1;

	nimera_gui_clear(&window.canvas, NIMERA_GUI_COLOR_BACKGROUND);
	nimera_gui_draw_text(&window.canvas, 24, 28, "Hello from the C SDK!",
		NIMERA_GUI_COLOR_TEXT);
	if (nimera_gui_window_present(&window, (const struct nimera_gui_damage *)0) != 0) {
		status = 1;
	} else {
		for (;;) {
			if (nimera_gui_window_next_event(&window, &event) != 0) {
				status = 1;
				break;
			}
			if (event.type == NIMERA_WINDOW_EVENT_CLOSE_REQUEST) break;
		}
	}
	nimera_gui_window_destroy(&window);
	return status;
}
