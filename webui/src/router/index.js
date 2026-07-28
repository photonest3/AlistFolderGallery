import { createRouter, createWebHistory } from 'vue-router'
import IndexView from '@/views/IndexView.vue'
import GalleryView from '@/views/GalleryView.vue'
import ViewerView from '@/views/ViewerView.vue'
import FlagsView from '@/views/FlagsView.vue'

const router = createRouter({
  history: createWebHistory(),
  routes: [
    { path: '/', name: 'index', component: IndexView },
    { path: '/gallery', name: 'gallery', component: GalleryView },
    { path: '/gallery/:id', name: 'gallery-detail', component: GalleryView, props: true },
    { path: '/viewer/:id', name: 'viewer', component: ViewerView, props: true },
    { path: '/flags', name: 'flags', component: FlagsView }
  ]
})

export default router
