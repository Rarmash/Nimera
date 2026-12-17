#include <nimera/gui.h>

/* The browser never opens a file for writing; editing is a separate app. */
#define LIST_TOP 68ULL
#define ROW_HEIGHT 22ULL
#define FOOTER_HEIGHT 48ULL
#define PAGE_MAX 32U

struct browser {
	char path[NIMERA_PATH_MAX];
	struct nimera_dir_entry page[PAGE_MAX];
	u64 first;
	u64 selected;
	u64 count;
	unsigned int visible;
	const char *status;
};

static const struct nimera_gui_rect up_rect = {12, 34, 72, 26};
static const struct nimera_gui_rect open_rect = {92, 34, 84, 26};

static u64 text_length(const char *text)
{
	u64 length = 0ULL;
	while (text[length] != '\0') ++length;
	return length;
}

static void copy_path(char *dest, const char *src)
{
	u64 i = 0ULL;
	do { dest[i] = src[i]; } while (src[i++] != '\0');
}

static int valid_component(const char *name, u64 length)
{
	if (length == 0ULL || length > NIMERA_DIR_NAME_MAX ||
	    (length == 1ULL && name[0] == '.') ||
	    (length == 2ULL && name[0] == '.' && name[1] == '.')) return 0;
	for (u64 i = 0ULL; i < length; ++i)
		if (name[i] == '/' || name[i] == '\0') return 0;
	return 1;
}

static int canonical_path(const char *path)
{
	u64 length = text_length(path), start = 1ULL;
	if (length == 0ULL || length >= NIMERA_PATH_MAX || path[0] != '/') return 0;
	if (length == 1ULL) return 1;
	for (u64 i = 1ULL; i <= length; ++i) {
		if (i == length || path[i] == '/') {
			if (!valid_component(path + start, i - start)) return 0;
			start = i + 1ULL;
		}
	}
	return 1;
}

static unsigned int page_rows(const struct nimera_gui_canvas *canvas)
{
	u64 usable = canvas->height > LIST_TOP + FOOTER_HEIGHT ?
		canvas->height - LIST_TOP - FOOTER_HEIGHT : 0ULL;
	u64 rows = usable / ROW_HEIGHT;
	return (unsigned int)(rows > PAGE_MAX ? PAGE_MAX : rows);
}

static int load_page(struct browser *browser, unsigned int rows)
{
	struct nimera_dir_entry entry;
	long long handle = nimera_open_directory(browser->path, text_length(browser->path));
	long long result = handle;
	browser->count = 0ULL;
	browser->visible = 0U;
	if (handle >= 0) {
		for (;;) {
			result = nimera_read_directory((u64)handle, &entry);
			if (result <= 0) break;
			if (browser->count >= browser->first && browser->visible < rows) {
				struct nimera_dir_entry *row = &browser->page[browser->visible++];
				row->type = entry.type;
				row->name_length = entry.name_length <= NIMERA_DIR_NAME_MAX ?
					entry.name_length : NIMERA_DIR_NAME_MAX;
				for (unsigned int i = 0U; i < row->name_length; ++i)
					row->name[i] = entry.name[i];
				row->name[row->name_length] = '\0';
			}
			++browser->count;
		}
		(void)nimera_close((u64)handle);
	}
	if (result < 0) {
		browser->count = 0ULL;
		browser->visible = 0U;
		browser->status = "Could not read this folder";
		return -1;
	}
	return 0;
}

static void refresh(struct browser *browser, unsigned int rows)
{
	u64 first = browser->first;
	if (load_page(browser, rows) != 0) return;
	if (browser->selected >= browser->count)
		browser->selected = browser->count != 0ULL ? browser->count - 1ULL : 0ULL;
	if (browser->selected < browser->first || rows == 0U)
		browser->first = browser->selected;
	if (rows != 0U && browser->selected - browser->first >= rows)
		browser->first = browser->selected - rows + 1ULL;
	if (browser->first != first) (void)load_page(browser, rows);
}

static void enter_folder(struct browser *browser, const char *path,
	unsigned int rows)
{
	long long handle = nimera_open_directory(path, text_length(path));
	if (handle < 0) {
		browser->status = "Could not open folder";
		return;
	}
	(void)nimera_close((u64)handle);
	copy_path(browser->path, path);
	browser->first = 0ULL;
	browser->selected = 0ULL;
	browser->status = (const char *)0;
	refresh(browser, rows);
}

static void go_up(struct browser *browser, unsigned int rows)
{
	char path[NIMERA_PATH_MAX];
	u64 length = text_length(browser->path);
	if (length <= 1ULL) return;
	copy_path(path, browser->path);
	while (length > 1ULL && path[length - 1ULL] != '/') --length;
	path[length > 1ULL ? length - 1ULL : 1ULL] = '\0';
	enter_folder(browser, path, rows);
}

static int selected_entry(const struct browser *browser)
{
	return browser->selected >= browser->first &&
		browser->selected - browser->first < browser->visible;
}

static void activate(struct browser *browser, unsigned int rows)
{
	char path[NIMERA_PATH_MAX];
	const struct nimera_dir_entry *entry;
	u64 length;
	if (!selected_entry(browser)) return;
	entry = &browser->page[browser->selected - browser->first];
	length = text_length(browser->path);
	if (length > 1ULL) ++length;
	if (!valid_component(entry->name, entry->name_length) ||
	    length + entry->name_length >= sizeof(path)) {
		browser->status = "Path too long or invalid";
		return;
	}
	copy_path(path, browser->path);
	if (length > 1ULL) path[length - 1ULL] = '/';
	for (unsigned int i = 0U; i < entry->name_length; ++i)
		path[length + i] = entry->name[i];
	path[length + entry->name_length] = '\0';
	if (entry->type == NIMERA_DIR_DIRECTORY) {
		enter_folder(browser, path, rows);
	} else if (entry->type == NIMERA_DIR_REGULAR) {
		browser->status = nimera_open_in_editor(path, text_length(path)) == 0 ?
			"Opened in NimEdit" : "Could not open file in NimEdit";
	}
}

static void draw_control(struct nimera_gui_canvas *canvas,
	struct nimera_gui_rect rect, const char *label, int enabled)
{
	nimera_gui_fill_rect(canvas, rect,
		enabled ? NIMERA_GUI_COLOR_BUTTON : NIMERA_GUI_COLOR_PANEL);
	nimera_gui_draw_rect(canvas, rect, NIMERA_GUI_COLOR_BORDER);
	nimera_gui_draw_text(canvas, rect.x + 10, rect.y + 5, label,
		enabled ? NIMERA_GUI_COLOR_TEXT : NIMERA_GUI_COLOR_BORDER);
}

static void draw(struct nimera_gui_window *window, const struct browser *browser)
{
	struct nimera_gui_canvas *canvas = &window->canvas;
	u64 footer = canvas->height > FOOTER_HEIGHT ? canvas->height - FOOTER_HEIGHT : 0ULL;
	nimera_gui_clear(canvas, NIMERA_GUI_COLOR_BACKGROUND);
	nimera_gui_draw_text(canvas, 12, 10, "Files", NIMERA_GUI_COLOR_ACCENT);
	nimera_gui_draw_text(canvas, 74, 10, browser->path, NIMERA_GUI_COLOR_TEXT);
	draw_control(canvas, up_rect, "Up", browser->path[1] != '\0');
	draw_control(canvas, open_rect, "Open", selected_entry(browser));
	for (unsigned int row = 0U; row < browser->visible; ++row) {
		const struct nimera_dir_entry *entry = &browser->page[row];
		long long y = (long long)(LIST_TOP + row * ROW_HEIGHT);
		if (browser->first + row == browser->selected && canvas->width > 24ULL)
			nimera_gui_fill_rect(canvas,
				(struct nimera_gui_rect){12, y, canvas->width - 24ULL, ROW_HEIGHT},
				NIMERA_GUI_COLOR_HOVER);
		nimera_gui_draw_text(canvas, 20, y + 3,
			entry->type == NIMERA_DIR_DIRECTORY ? "[Dir]" : "[File]",
			entry->type == NIMERA_DIR_DIRECTORY ? NIMERA_GUI_COLOR_ACCENT :
				NIMERA_GUI_COLOR_TEXT);
		nimera_gui_draw_text(canvas, 92, y + 3, entry->name, NIMERA_GUI_COLOR_TEXT);
	}
	if (browser->count == 0ULL && browser->status == (const char *)0 && footer > LIST_TOP)
		nimera_gui_draw_text(canvas, 20, LIST_TOP + 3, "This folder is empty",
			NIMERA_GUI_COLOR_TEXT);
	nimera_gui_fill_rect(canvas,
		(struct nimera_gui_rect){0, (long long)footer, canvas->width, FOOTER_HEIGHT},
		NIMERA_GUI_COLOR_PANEL);
	nimera_gui_draw_text(canvas, 12, (long long)footer + 5,
		"Arrows Select | Enter Open | Backspace Up | Ctrl-R Refresh", NIMERA_GUI_COLOR_TEXT);
	if (browser->status != (const char *)0)
		nimera_gui_draw_text(canvas, 12, (long long)footer + 25,
			browser->status, NIMERA_GUI_COLOR_ACCENT);
	(void)nimera_gui_window_present(window, (const struct nimera_gui_damage *)0);
}

int main(int argc, char **argv)
{
	static struct browser browser;
	struct nimera_gui_window window;
	struct nimera_window_event event;
	unsigned int rows;
	if (argc > 2 || (argc == 2 && !canonical_path(argv[1]))) return 2;
	copy_path(browser.path, "/");
	if (nimera_gui_window_create(&window, 620U, 400U, "Files", 5ULL,
		NIMERA_WINDOW_CLOSABLE | NIMERA_WINDOW_RESIZABLE) != 0) return 1;
	rows = page_rows(&window.canvas);
	refresh(&browser, rows);
	if (argc == 2) enter_folder(&browser, argv[1], rows);
	draw(&window, &browser);
	while (nimera_gui_window_next_event(&window, &event) == 0) {
		if (event.type == NIMERA_WINDOW_EVENT_CLOSE_REQUEST) break;
		if (event.type == NIMERA_WINDOW_EVENT_RESIZED) {
			rows = page_rows(&window.canvas);
			refresh(&browser, rows);
		} else if (event.type == NIMERA_WINDOW_KEY) {
			if ((event.modifiers & NIMERA_KEY_MOD_CTRL) != 0U) {
				if (event.ch == 'q') break;
				if (event.ch != 'r') continue;
				browser.status = (const char *)0;
				refresh(&browser, rows);
			} else {
				u64 previous = browser.selected;
				switch (event.key_code) {
				case NIMERA_KEY_UP: if (browser.selected > 0) --browser.selected; break;
				case NIMERA_KEY_DOWN: if (browser.selected + 1ULL < browser.count)
					++browser.selected;
					break;
				case NIMERA_KEY_HOME: browser.selected = 0ULL; break;
				case NIMERA_KEY_END: if (browser.count != 0ULL)
					browser.selected = browser.count - 1ULL;
					break;
				case NIMERA_KEY_LEFT:
				case NIMERA_KEY_BACKSPACE: go_up(&browser, rows); break;
				case NIMERA_KEY_RIGHT:
				case NIMERA_KEY_ENTER: activate(&browser, rows); break;
				default: continue;
				}
				if (previous != browser.selected && !selected_entry(&browser))
					refresh(&browser, rows);
			}
		} else if (event.type == NIMERA_WINDOW_POINTER_BUTTON_UP && event.button == 1U) {
			if (nimera_gui_rect_contains(up_rect, (long long)event.x, (long long)event.y))
				go_up(&browser, rows);
			else if (nimera_gui_rect_contains(open_rect, (long long)event.x, (long long)event.y))
				activate(&browser, rows);
			else if (window.canvas.width > 24ULL && event.x >= 12ULL &&
				 event.x < window.canvas.width - 12ULL &&
				 event.y >= LIST_TOP && (event.y - LIST_TOP) / ROW_HEIGHT < browser.visible)
				browser.selected = browser.first + (event.y - LIST_TOP) / ROW_HEIGHT;
			else continue;
		} else continue;
		draw(&window, &browser);
	}
	nimera_gui_window_destroy(&window);
	return 0;
}
