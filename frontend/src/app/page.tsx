'use client'
import { Home } from 'lucide-react'

export default function HomePage() {
  return (
    <div className="flex min-h-screen">
      <aside className="w-64 border-r border-gray-200 p-4">
        <h1 className="text-2xl font-bold text-primary-600 mb-8">SocialPlatform</h1>
        <button className="flex items-center gap-4 w-full p-3 rounded-xl bg-primary-50 text-primary-600">
          <Home className="w-5 h-5" /><span>Home</span>
        </button>
      </aside>
      <main className="flex-1 max-w-2xl">
        <header className="sticky top-0 bg-white border-b border-gray-200 p-4">
          <h2 className="text-xl font-bold">Home</h2>
        </header>
        <div className="p-4 border-b border-gray-200">
          <textarea placeholder="What is happening?" className="w-full bg-transparent border-none resize-none focus:outline-none" />
          <div className="flex justify-end pt-3">
            <button className="px-4 py-2 bg-primary-500 text-white rounded-full">Post</button>
          </div>
        </div>
      </main>
    </div>
  )
}
