# CoreZip ☁️

**CoreZip** is a secure, high-performance web-based file compression engine. It pairs a lightning-fast custom C++ backend (implementing Huffman Coding) with a beautiful, modern React frontend.

## ✨ Features
- **High-Performance Compression**: Custom C++ implementation of Huffman Coding to shrink your files instantly.
- **Secure by Default**: Files can be locked with passwords and securely tied to your user account.
- **Modern UI/UX**: Built with React and Tailwind CSS, featuring full Light/Dark mode support and sleek glassmorphic designs.
- **Analytics Dashboard**: Track your total processed files, data saved, and average compression ratios via a personalized profile dashboard.

## 📸 Screenshots

*(Note: Replace these paths with the actual paths where you save your screenshots)*

### Dashboard (Dark Mode)
![Dashboard](docs/dashboard.png)

### Login Page
![Login Page](docs/login.png)

### Profile & Analytics
![Profile Analytics](docs/profile.png)

## 🛠️ Tech Stack
- **Frontend**: React, TypeScript, Vite, Tailwind CSS, Framer Motion
- **Backend**: C++17, Crow (C++ Microframework), MySQL
- **Database**: MySQL Server (Stores users & compression logs)

## 🚀 Getting Started

### Prerequisites
- Node.js (v18+)
- CMake (v3.14+) & C++17 compatible compiler
- MySQL Server

### 1. Setup Backend
```bash
cd backend
mkdir build && cd build
cmake ..
make -j4
./cloudzip_server
```

*(Ensure MySQL is running on localhost with your configured credentials before starting the server).*

### 2. Setup Frontend
```bash
cd frontend
npm install
npm run dev
```

## 🤝 Contributing
Contributions, issues and feature requests are welcome! Feel free to check the issues page.

## 📝 License
This project is developed by **Ayush Raj, IIT Guwahati**.
