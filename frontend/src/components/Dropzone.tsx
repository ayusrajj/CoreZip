import { useCallback, useState } from 'react';
import { useDropzone } from 'react-dropzone';
import { Loader2, CheckCircle, FileCode, FolderArchive, File as FileIcon, X, Unlock } from 'lucide-react';
import axios from 'axios';
import { toast } from 'sonner';
import { motion, AnimatePresence } from 'framer-motion';

const TOOLS = [
  {
    id: 'HUFFMAN',
    name: 'Huffman',
    desc: 'High-security custom entropy coder',
    icon: 'code'
  },
  {
    id: 'ZIP',
    name: 'ZIP',
    desc: 'Package files into a standard zip archive',
    icon: 'archive'
  },
  {
    id: 'DECOMPRESS',
    name: 'Decompress (Huffman)',
    desc: 'Restore a .huff file to its original format',
    icon: 'unlock'
  },
  {
    id: 'UNZIP',
    name: 'Extract (ZIP)',
    desc: 'Extract the contents of a .zip file',
    icon: 'archive'
  }
];

export default function Dropzone({ onUploadSuccess, userEmail }: { onUploadSuccess: () => void, userEmail: string }) {
  const [selectedFile, setSelectedFile] = useState<File | null>(null);
  const [selectedTool, setSelectedTool] = useState(TOOLS[0]);
  const [uploading, setUploading] = useState(false);
  const [success, setSuccess] = useState(false);
  const [filePassword, setFilePassword] = useState('');

  const onDrop = useCallback((acceptedFiles: File[]) => {
    if (acceptedFiles.length > 0) {
      setSelectedFile(acceptedFiles[0]);
    }
  }, []);

  const handleSubmit = async () => {
    if (!selectedFile) return;

    const formData = new FormData();
    formData.append('file', selectedFile);
    formData.append('filename', selectedFile.name);
    formData.append('owner_email', userEmail);
    formData.append('operation', selectedTool.id);
    if (filePassword.trim() !== '') {
      formData.append('password', filePassword.trim());
    }

    setUploading(true);
    setSuccess(false);

    try {
      const res = await axios.post(`http://${window.location.hostname}:8080/api/compress`, formData, {
        headers: { 'Content-Type': 'multipart/form-data' }
      });
      
      const { ratio, time_ms } = res.data;
      toast.success(`File processed! Saved ${ratio.toFixed(1)}% space in ${time_ms}ms.`);
      setSuccess(true);
      onUploadSuccess();
      
      setTimeout(() => {
        setSuccess(false);
        setSelectedFile(null); // Reset after success
        setFilePassword('');
      }, 3000);
    } catch (err) {
      console.error(err);
      toast.error('Failed to process the file.');
    } finally {
      setUploading(false);
    }
  };

  const { getRootProps, getInputProps, isDragActive } = useDropzone({ 
    onDrop,
    disabled: uploading || success
  });

  return (
    <div className="glass rounded-2xl p-6 h-full flex flex-col relative overflow-hidden min-h-[400px]">
      <h2 className="text-xl font-semibold mb-4 text-slate-900 dark:text-white">Compress & Archive</h2>
      
      <AnimatePresence mode="wait">
        {!selectedFile ? (
          <motion.div 
            key="dropzone"
            initial={{ opacity: 0 }}
            animate={{ opacity: 1 }}
            exit={{ opacity: 0, scale: 0.95 }}
            className="flex-1 flex flex-col"
          >
            <div 
              {...getRootProps()} 
              className={`flex-1 flex flex-col items-center justify-center border-2 border-dashed rounded-xl p-8 text-center cursor-pointer transition-all duration-300 relative
                ${isDragActive ? 'border-blue-400 bg-blue-50 dark:bg-blue-500/10 shadow-[0_0_20px_rgba(59,130,246,0.3)]' : 'border-slate-300 dark:border-slate-600/50 hover:border-blue-500/50 hover:bg-slate-100 dark:hover:bg-slate-800/40'}`}
            >
              <input {...getInputProps()} />
              <FileIcon className="w-16 h-16 mx-auto text-blue-400 mb-4" />
              <p className="text-slate-700 dark:text-slate-200 font-medium text-lg">
                Drag & drop your file here
              </p>
              <p className="text-slate-500 dark:text-slate-400 text-sm mt-2 bg-slate-200 dark:bg-slate-800/50 inline-block px-3 py-1 rounded-full">
                or click to browse
              </p>
            </div>
          </motion.div>
        ) : (
          <motion.div 
            key="config"
            initial={{ opacity: 0, y: 20 }}
            animate={{ opacity: 1, y: 0 }}
            exit={{ opacity: 0 }}
            className="flex-1 flex flex-col space-y-6"
          >
            {/* Selected File Card */}
            <div className="bg-white/50 dark:bg-slate-900/50 border border-slate-300 dark:border-slate-700/50 p-4 rounded-xl flex items-center justify-between">
              <div className="flex items-center space-x-3 overflow-hidden">
                <FileIcon className="w-8 h-8 text-blue-500 dark:text-blue-400 flex-shrink-0" />
                <div className="overflow-hidden">
                  <p className="text-sm font-medium text-slate-900 dark:text-white truncate max-w-[200px]">
                    {selectedFile.name}
                  </p>
                  <p className="text-xs text-slate-500 dark:text-slate-400 mt-1">{(selectedFile.size / 1024).toFixed(1)} KB</p>
                </div>
              </div>
              <button 
                onClick={() => setSelectedFile(null)}
                className="p-2 text-slate-400 hover:text-red-400 hover:bg-red-500/10 rounded-lg transition-colors"
                title="Remove file"
                disabled={uploading || success}
              >
                <X className="w-5 h-5" />
              </button>
            </div>

            {/* Tool Selection */}
            <div>
              <h3 className="text-sm font-bold text-slate-600 dark:text-slate-300 uppercase tracking-wider mb-3">Select Operation</h3>
              <div className="grid grid-cols-2 gap-3">
                {TOOLS.map((tool) => (
                  <button
                    key={tool.id}
                    onClick={() => setSelectedTool(tool)}
                    disabled={uploading || success}
                    className={`flex items-center space-x-2 p-3 rounded-xl border transition-all duration-200 
                      ${selectedTool.id === tool.id 
                        ? 'bg-blue-50 dark:bg-blue-500/20 border-blue-500 dark:border-blue-400 text-blue-700 dark:text-blue-300 shadow-[0_0_15px_rgba(59,130,246,0.2)]' 
                        : 'border-slate-300 dark:border-slate-700/50 bg-slate-100 dark:bg-slate-800/30 text-slate-600 dark:text-slate-400 hover:border-slate-400 dark:hover:border-slate-500 hover:text-slate-900 dark:hover:text-slate-200'}`}
                  >
                      {tool.icon === 'code' && <FileCode className="w-5 h-5" />}
                      {tool.icon === 'archive' && <FolderArchive className="w-5 h-5" />}
                      {tool.icon === 'unlock' && <Unlock className="w-5 h-5" />}
                      <span className="text-sm font-bold tracking-tight">{tool.name}</span>
                    </button>
                ))}
              </div>
            </div>

            {/* Password Input */}
            <div>
              <h3 className="text-sm font-bold text-slate-600 dark:text-slate-300 uppercase tracking-wider mb-3">Set Password (Optional)</h3>
              <input
                type="password"
                value={filePassword}
                onChange={(e) => setFilePassword(e.target.value)}
                disabled={uploading || success}
                placeholder="Secure password for download"
                className="w-full bg-white dark:bg-slate-900/50 border border-slate-300 dark:border-slate-700/50 rounded-xl p-3 text-slate-900 dark:text-white placeholder-slate-400 dark:placeholder-slate-500 focus:outline-none focus:border-blue-500 dark:focus:border-blue-400 focus:ring-1 focus:ring-blue-500 dark:focus:ring-blue-400 transition-all"
              />
            </div>

            <div className="flex-1"></div>

            {/* Submit Button */}
            <button
              onClick={handleSubmit}
              disabled={uploading || success}
              className="w-full py-3.5 rounded-xl font-bold uppercase tracking-wider text-sm transition-all duration-300 flex items-center justify-center space-x-2
                bg-blue-600 hover:bg-blue-500 text-white shadow-[0_0_20px_rgba(37,99,235,0.4)] disabled:opacity-50 disabled:cursor-not-allowed"
            >
              {uploading ? (
                <>
                  <Loader2 className="w-5 h-5 animate-spin" />
                  <span>Processing...</span>
                </>
              ) : success ? (
                <>
                  <CheckCircle className="w-5 h-5 text-emerald-300" />
                  <span className="text-emerald-50">Done!</span>
                </>
              ) : (
                <span>Submit</span>
              )}
            </button>
          </motion.div>
        )}
      </AnimatePresence>
    </div>
  );
}
