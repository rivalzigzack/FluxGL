// SPDX-License-Identifier: LGPL-3.0-or-later
// A burst of releases may exhaust the fixed list. Overflow pages belong
// to the same frame slot and retire on the same GPU-safe boundary.
typedef struct FluxPurgePage {
	struct FluxPurgePage *next;
	unsigned used;
	void *items[64];
} FluxPurgePage;

static FluxPurgePage *overflow_pages[FRAME_PURGE_SLOTS];

void flux_defer_overflow(void *ptr) {
	FluxPurgePage *page = overflow_pages[frame_purge_idx];
	if (!page || page->used == 64) {
		page = malloc(sizeof(*page));
		if (!page) {
			// Never free memory the GPU could still be reading.
#ifdef DEBUG_GC
			vgl_log("Failed to extend deferred release list.\n");
#endif
			return;
		}
		page->next = overflow_pages[frame_purge_idx];
		page->used = 0;
		overflow_pages[frame_purge_idx] = page;
	}
	page->items[page->used++] = ptr;
}

static void flux_collect_overflow(int slot) {
	FluxPurgePage *page = overflow_pages[slot];
	overflow_pages[slot] = NULL;
	while (page) {
		FluxPurgePage *next = page->next;
		for (unsigned i = 0; i < page->used; i++) {
			vgl_free(page->items[i]);
		}
		free(page);
		page = next;
	}
}
