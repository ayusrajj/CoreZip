import { Download, Clock, File, Trash2, Ghost, Info, FileVideo, FileImage, FolderArchive, FileText, Lock } from 'lucide-react';
import { motion, AnimatePresence } from 'framer-motion';
import axios from 'axios';
import { toast } from 'sonner';

export default function HistoryTable({ history, onRefresh, userEmail }: { history: any[], onRefresh: () => void, userEmail: string }) {
  const getFileIcon = (opType: string) => {
    const op = (opType || '').toUpperCase();
    switch (op) {
      case 'PDF':
        return <FileText className="w-4 h-4 text-red-400" />;
      case 'VIDEO':
        return <FileVideo className="w-4 h-4 text-pink-400" />;
      case 'JPG':
      case 'PNG':
        return <FileImage className="w-4 h-4 text-emerald-400" />;
      case 'ZIP':
      case 'TARGZ':
        return <FolderArchive className="w-4 h-4 text-amber-400" />;
      case 'UNZIP':
        return <FolderArchive className="w-4 h-4 text-indigo-400" />;
      default:
        return <File className="w-4 h-4 text-blue-400" />;
    }
  };

  const getOpBadge = (opType: string) => {
    const op = (opType || '').toUpperCase();
    let bg = 'bg-blue-500/10 text-blue-300 border-blue-500/20';
    if (op === 'PDF') bg = 'bg-red-500/10 text-red-300 border-red-500/20';
    else if (op === 'VIDEO') bg = 'bg-pink-500/10 text-pink-300 border-pink-500/20';
    else if (op === 'JPG' || op === 'PNG') bg = 'bg-emerald-500/10 text-emerald-300 border-emerald-500/20';
    else if (op === 'ZIP' || op === 'TARGZ') bg = 'bg-amber-500/10 text-amber-300 border-amber-500/20';
    else if (op === 'UNZIP') bg = 'bg-indigo-500/10 text-indigo-300 border-indigo-500/20';
    
    return (
      <span className={`text-[10px] uppercase font-bold border px-2 py-0.5 rounded-full ${bg}`}>
        {op}
      </span>
    );
  };

  const getDownloadName = (filename: string, opType: string) => {
    const dotIndex = filename.lastIndexOf('.');
    const nameWithoutExt = dotIndex !== -1 ? filename.substring(0, dotIndex) : filename;
    const ext = dotIndex !== -1 ? filename.substring(dotIndex + 1) : '';

    const op = (opType || '').toUpperCase();
    if (op === 'HUFFMAN') {
      return `${filename}.huff`;
    } else if (op === 'ZIP') {
      return `${nameWithoutExt}.zip`;
    } else if (op === 'UNZIP') {
      return filename.replace('.zip', '');
    } else if (op === 'TARGZ') {
      return `${nameWithoutExt}.tar.gz`;
    } else if (op === 'JPG') {
      return `${nameWithoutExt}_compressed.jpg`;
    } else if (op === 'PNG') {
      return `${nameWithoutExt}_compressed.png`;
    } else if (op === 'PDF') {
      return `${nameWithoutExt}_compressed.pdf`;
    } else if (op === 'VIDEO') {
      return `${nameWithoutExt}_compressed.mp4`;
    }
    return `${nameWithoutExt}_compressed.${ext || 'bin'}`;
  };
  const formatBytes = (bytes: number): string => {
    if (bytes === 0) return '0 B';
    if (bytes < 0) return '-' + formatBytes(-bytes);
    const k = 1024;
    const sizes = ['B', 'KB', 'MB', 'GB'];
    const i = Math.floor(Math.log(bytes) / Math.log(k));
    return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
  };

  const handleDownload = async (fileId: string, filename: string, opType: string, hasPassword?: boolean) => {
    if (!fileId) {
      toast.error("File ID is missing for this entry.");
      return;
    }
    
    let passwordParam = '';
    if (hasPassword) {
      const pwd = window.prompt("This file is password protected. Enter password:");
      if (!pwd) {
        toast.error("Password is required to download this file.");
        return;
      }
      passwordParam = `&password=${encodeURIComponent(pwd)}`;
    }
    
    try {
      const response = await axios.get(`http://${window.location.hostname}:8080/api/download/${fileId}?email=${encodeURIComponent(userEmail)}${passwordParam}`, {
        responseType: 'blob'
      });
      
      const url = window.URL.createObjectURL(new Blob([response.data]));
      const link = document.createElement('a');
      link.href = url;
      
      const downloadName = getDownloadName(filename, opType);
      link.setAttribute('download', downloadName);
      document.body.appendChild(link);
      link.click();
      document.body.removeChild(link);
      
      toast.success("Download started!");
    } catch (err: any) {
      console.error(err);
      if (err.response?.status === 401) {
        toast.error("Incorrect password.");
      } else if (err.response?.status === 403) {
        toast.error("Unauthorized: You do not have permission to download this file.");
      } else {
        toast.error("Failed to download file.");
      }
    }
  };

  const handleDelete = async (id: number) => {
    try {
      await axios.delete(`http://${window.location.hostname}:8080/api/history/${id}?email=${encodeURIComponent(userEmail)}`);
      toast.success("History log deleted successfully.");
      onRefresh();
    } catch (err: any) {
      console.error(err);
      if (err.response?.status === 403) {
        toast.error("Unauthorized: You cannot delete this file.");
      } else {
        toast.error("Failed to delete log.");
      }
    }
  };

  return (
    <div className="glass rounded-2xl p-6 h-full flex flex-col border border-white/5 shadow-xl relative overflow-hidden">
      <div className="absolute top-0 right-0 w-64 h-64 bg-blue-500/5 rounded-full blur-3xl -mr-32 -mt-32 pointer-events-none"></div>
      
      <h2 className="text-xl font-bold mb-6 text-slate-900 dark:text-white flex items-center space-x-2 relative z-10">
        <Clock className="w-5 h-5 text-blue-400" />
        <span>Files</span>
      </h2>
      
      <div className="overflow-y-auto flex-1 relative z-10 max-h-[500px]">
        <table className="w-full text-left border-collapse">
          <thead className="sticky top-0 bg-slate-50 dark:bg-slate-900 z-20">
            <tr className="border-b border-white/10 text-slate-500 dark:text-slate-400 text-sm font-semibold tracking-wider uppercase">
              <th className="py-3 px-2">Filename</th>
              <th className="py-3 px-2">Size</th>
              <th className="py-3 px-2 text-right">Actions</th>
            </tr>
          </thead>
          <tbody className="relative">
            <AnimatePresence>
              {history.length === 0 ? (
                <motion.tr 
                  initial={{ opacity: 0 }}
                  animate={{ opacity: 1 }}
                  exit={{ opacity: 0 }}
                >
                  <td colSpan={3} className="py-16 text-center text-slate-500">
                    <div className="flex flex-col items-center justify-center space-y-3">
                      <Ghost className="w-12 h-12 text-slate-600 opacity-50" />
                      <p className="text-base font-medium">No compression history found</p>
                      <p className="text-sm">Upload a file to see magic happen.</p>
                    </div>
                  </td>
                </motion.tr>
              ) : (
                history.map((item, idx) => {
                  const increased = item.ratio > 100;
                  return (
                    <motion.tr 
                      key={item.id}
                      initial={{ opacity: 0, y: 10 }}
                      animate={{ opacity: 1, y: 0 }}
                      exit={{ opacity: 0, x: -20 }}
                      transition={{ delay: idx * 0.05 }}
                      className="border-b border-slate-200 dark:border-white/5 hover:bg-slate-50 dark:hover:bg-white/[0.02] transition-colors group"
                    >
                      <td className="py-4 px-2 flex flex-col space-y-1">
                        <div className="flex items-center space-x-3">
                          {getFileIcon(item.operation)}
                          <span className="font-medium text-slate-900 dark:text-slate-300 truncate block max-w-[150px] lg:max-w-[200px]" title={item.filename}>
                            {item.filename}
                          </span>
                        </div>
                        <div className="flex flex-wrap gap-2 items-center">
                          {getOpBadge(item.operation)}
                          {item.allowed_email && (
                            <span className="text-[10px] text-purple-600 dark:text-purple-400 bg-purple-100 dark:bg-purple-500/10 px-2 py-0.5 rounded-full self-start">
                              Shared w/ {item.allowed_email}
                            </span>
                          )}
                          {item.has_password && (
                            <span className="inline-flex items-center space-x-1 px-2.5 py-0.5 rounded-full text-[10px] font-bold bg-blue-100 dark:bg-blue-500/10 text-blue-700 dark:text-blue-400 border border-blue-300 dark:border-blue-500/20 uppercase tracking-wider mt-1.5">
                              <Lock className="w-3 h-3" />
                              <span>Protected</span>
                            </span>
                          )}
                        </div>
                      </td>
                      <td className="py-4 px-2 text-slate-800 dark:text-slate-300 font-mono text-sm">{formatBytes(item.original_size)}</td>
                      <td className="py-4 px-2 text-right">
                        <div className="flex items-center justify-end space-x-2">
                          <button 
                            onClick={() => handleDownload(item.file_id, item.filename, item.operation, item.has_password)}
                            className="p-2 rounded-lg bg-blue-500/10 hover:bg-blue-500/20 text-blue-600 dark:text-blue-400 transition-colors"
                            title="Download compressed file"
                          >
                            <Download className="w-4 h-4" />
                          </button>
                          {item.owner_email === userEmail && (
                            <button 
                              onClick={() => handleDelete(item.id)}
                              className="p-2 rounded-lg bg-red-500/10 hover:bg-red-500/20 text-red-400 transition-colors"
                              title="Delete entry"
                            >
                              <Trash2 className="w-4 h-4" />
                            </button>
                          )}
                        </div>
                      </td>
                    </motion.tr>
                  );
                })
              )}
            </AnimatePresence>
          </tbody>
        </table>
      </div>
    </div>
  );
}
