<template>
  <div>
    <div v-if="!galleryId">
      <h1>图库</h1>
      <div v-if="loading" class="spinner"></div>
      <div v-else-if="error" class="card" style="border-color: var(--danger)">
        ⚠️ 无法连接后端服务（localhost:8080）。
      </div>
      <div v-else class="grid" style="margin-top: 20px">
        <div v-for="g in galleries" :key="g.id" class="card" @click="open(g.id)" style="cursor: pointer">
          <div class="title">{{ g.name }}</div>
          <div class="meta" style="padding: 0; margin-top: 6px">{{ g.count }} 张</div>
        </div>
        <div v-if="!galleries.length" class="empty">暂无图库</div>
      </div>
    </div>

    <div v-else>
      <button class="btn" @click="back">← 返回</button>
      <h1 style="margin: 14px 0">{{ galleryName }}</h1>
      <div v-if="loading" class="spinner"></div>
      <div v-else-if="error" class="card" style="border-color: var(--danger)">⚠️ 无法连接后端服务。</div>
      <div v-else class="grid" style="margin-top: 18px">
        <ImageCard v-for="img in images" :key="img.id" :image="img" @open="view" />
        <div v-if="!images.length" class="empty">该图库暂无图片</div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted, watch } from 'vue'
import { useRouter } from 'vue-router'
import { api } from '@/api/client'
import ImageCard from '@/components/ImageCard.vue'

const props = defineProps({ id: { type: String, default: '' } })
const router = useRouter()

const galleryId = ref(props.id || '')
const galleries = ref([])
const images = ref([])
const galleryName = ref('')
const loading = ref(true)
const error = ref(false)

function open(id) { router.push(`/gallery/${id}`) }
function back() { router.push('/gallery') }
function view(id) { router.push(`/viewer/${id}`) }

async function load() {
  loading.value = true
  error.value = false
  try {
    if (!galleryId.value) {
      galleries.value = await api.listGalleries()
    } else {
      const g = await api.getGallery(galleryId.value)
      galleryName.value = g.name
      images.value = await api.listImages(galleryId.value)
    }
  } catch (e) {
    error.value = true
  } finally {
    loading.value = false
  }
}

onMounted(load)
watch(() => props.id, (v) => { galleryId.value = v || ''; load() })
</script>

<style scoped>
h1 { margin: 0; }
</style>
