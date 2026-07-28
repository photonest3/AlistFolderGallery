<template>
  <div>
    <button class="btn" @click="back">← 返回</button>
    <h1 v-if="image.name" style="margin: 14px 0">{{ image.name }}</h1>
    <div v-if="loading" class="spinner"></div>
    <div v-else-if="error" class="card" style="border-color: var(--danger)">⚠️ 无法加载图片（localhost:8080）。</div>
    <img v-else class="viewer-img" :src="src" :alt="image.name" />
  </div>
</template>

<script setup>
import { ref, onMounted } from 'vue'
import { useRouter } from 'vue-router'
import { api, imageUrl } from '@/api/client'

const props = defineProps({ id: { type: String, required: true } })
const router = useRouter()
const image = ref({})
const src = imageUrl(props.id, 'full')
const loading = ref(true)
const error = ref(false)

function back() { router.push('/gallery') }

onMounted(async () => {
  try {
    image.value = await api.getImage(props.id)
  } catch (e) {
    error.value = true
  } finally {
    loading.value = false
  }
})
</script>

<style scoped>
h1 { margin: 0; }
</style>
