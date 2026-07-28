<template>
  <div class="card thumb" @click="$emit('open', image.id)">
    <img :src="thumb" :alt="image.name" loading="lazy" />
    <div class="meta">
      <div class="title">{{ image.name }}</div>
      <div>{{ image.width }}×{{ image.height }} · {{ formatSize(image.size) }}</div>
    </div>
  </div>
</template>

<script setup>
import { computed } from 'vue'
import { imageUrl } from '@/api/client'

const props = defineProps({ image: { type: Object, required: true } })
defineEmits(['open'])

const thumb = computed(() => imageUrl(props.image.id, 'thumb'))

function formatSize(bytes) {
  if (!bytes) return '—'
  const mb = bytes / (1024 * 1024)
  return mb >= 1 ? mb.toFixed(1) + ' MB' : (bytes / 1024).toFixed(0) + ' KB'
}
</script>
