// SPDX-License-Identifier: LGPL-3.0-or-later
// The worker publishes decoded RGBA8 spans. Only the GL thread uploads.
#include "shared.h"

enum { QUEUE_SIZE = 16 };
static VglUpload jobs[QUEUE_SIZE];
static uint32_t head, tail;

GLboolean vglQueueRGBA8(const VglUpload *job) {
	if (!job || !job->pixels || job->width <= 0 || job->height <= 0 ||
	    job->width > GXM_TEX_MAX_SIZE || job->height > GXM_TEX_MAX_SIZE) {
		return GL_FALSE;
	}
	uint32_t write = __atomic_load_n(&head, __ATOMIC_RELAXED);
	if (write - __atomic_load_n(&tail, __ATOMIC_ACQUIRE) == QUEUE_SIZE) {
		return GL_FALSE;
	}
	jobs[write % QUEUE_SIZE] = *job;
	// Publish the descriptor only after the pointer and dimensions are visible.
	__atomic_store_n(&head, write + 1, __ATOMIC_RELEASE);
	return GL_TRUE;
}

uint32_t vglNextRGBA8Bytes(void) {
	uint32_t read = __atomic_load_n(&tail, __ATOMIC_RELAXED);
	if (read == __atomic_load_n(&head, __ATOMIC_ACQUIRE)) {
		return 0;
	}
	const VglUpload *job = &jobs[read % QUEUE_SIZE];
	return 4u * job->width * job->height;
}

static GLuint upload_rgba8(VglUpload job) {
	GLuint id = 0;
	glGenTextures(1, &id);
	if (id) {
		int previous = unpack_row_len;
		unpack_row_len = 0;
		glTextureImage2D(id, 0, GL_RGBA, job.width, job.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, job.pixels);
		unpack_row_len = previous;
		if (texture_slots[id].status != TEX_VALID || !texture_slots[id].data) {
			glDeleteTextures(1, &id);
			id = 0;
		}
	}
	return id;
}

uint32_t vglDrainRGBA8(uint32_t byte_budget, VglUploadResult *results, uint32_t capacity) {
	if (!results || !capacity) {
		return 0;
	}
	uint32_t read = __atomic_load_n(&tail, __ATOMIC_RELAXED);
	const uint32_t available = __atomic_load_n(&head, __ATOMIC_ACQUIRE) - read;
	uint32_t done = 0;
	while (done < available && done < capacity) {
		VglUpload job = jobs[(read + done) % QUEUE_SIZE];
		uint32_t bytes = 4u * job.width * job.height;
		if (bytes > byte_budget) {
			break;
		}
		byte_budget -= bytes;
		results[done++] = (VglUploadResult){job.ticket, bytes, upload_rgba8(job)};
	}
	// Release queue slots only after the render thread has read the pixels.
	if (done) {
		__atomic_store_n(&tail, read + done, __ATOMIC_RELEASE);
	}
	return done;
}

GLboolean vglConsumeRGBA8(uint32_t byte_budget, uint32_t *ticket, GLuint *texture_id) {
	VglUploadResult result;
	if (!ticket || !texture_id || !vglDrainRGBA8(byte_budget, &result, 1)) {
		return GL_FALSE;
	}
	*ticket = result.ticket;
	*texture_id = result.texture_id;
	return GL_TRUE;
}
