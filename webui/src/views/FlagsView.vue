<template>
  <div>
    <h1>实验功能</h1>
    <p class="sub">类似 <code>chrome://flags</code> 的内部开关页。开关保存在本地，并会同步到后端（如可用）。</p>

    <input class="flags-search" v-model="query" placeholder="搜索实验功能…" />

    <FlagToggle
      v-for="f in filtered"
      :key="f.key"
      :flag="f"
      v-model="values[f.key]"
      @update:modelValue="onChange(f.key, $event)"
    />

    <div v-if="!filtered.length" class="empty">没有匹配的实验功能</div>

    <div style="margin-top: 24px; display: flex; gap: 12px; align-items: center">
      <button class="btn btn-primary" @click="relaunch">重新启动以应用</button>
      <button class="btn" @click="reset">全部恢复默认</button>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, inject } from 'vue'
import { api } from '@/api/client'
import FlagToggle from '@/components/FlagToggle.vue'

const toast = inject('toast')

const DEFAULTS = [
  { key: 'hw_accel', name: '硬件加速解码', description: '使用 GPU 加速图像解码与缩放。' },
  { key: 'webp_thumb', name: 'WebP 缩略图', description: '以 WebP 格式生成缩略图，减少磁盘占用。' },
  { key: 'face_recog', name: '人脸识别分组', description: '扫描人脸并自动建议人物分组（实验性）。' },
  { key: 'dark_default', name: '默认深色主题', description: '首次启动时默认使用深色主题。' },
  { key: 'lazy_load', name: '懒加载大图', description: '视口内才加载原图，提升大图库流畅度。' },
  { key: 'auto_tag', name: 'AI 自动标签', description: '根据图像内容自动生成标签（实验性）。' }
]

const STORAGE_KEY = 'photonest-flags'
const query = ref('')
const values = ref({})

const filtered = computed(() => {
  const q = query.value.trim().toLowerCase()
  return DEFAULTS.filter(f =>
    !q || f.name.toLowerCase().includes(q) || f.description.toLowerCase().includes(q)
  )
})

function load() {
  try {
    const saved = JSON.parse(localStorage.getItem(STORAGE_KEY) || '{}')
    DEFAULTS.forEach(f => { values.value[f.key] = !!saved[f.key] })
  } catch {
    DEFAULTS.forEach(f => { values.value[f.key] = false })
  }
}

function persist() {
  localStorage.setItem(STORAGE_KEY, JSON.stringify(values.value))
  // Best-effort sync to backend; ignore failure (backend may not be running).
  api.setFlags({ ...values.value }).catch(() => {})
}

function onChange(key, val) {
  values.value[key] = val
  persist()
}

function relaunch() {
  persist()
  toast('设置已保存，重新启动应用以生效')
}

function reset() {
  DEFAULTS.forEach(f => { values.value[f.key] = false })
  persist()
  toast('已恢复默认')
}

onMounted(load)
</script>

<style scoped>
.sub { color: var(--text-dim); margin-top: 6px; }
h1 { margin: 0; }
code { background: var(--surface-2); padding: 2px 6px; border-radius: 6px; }
</style>
