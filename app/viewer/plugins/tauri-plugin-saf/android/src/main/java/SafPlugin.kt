package dev.kiotty.saf

import android.app.Activity
import android.content.Intent
import android.database.Cursor
import android.net.Uri
import android.provider.DocumentsContract
import android.provider.DocumentsContract.Document
import androidx.activity.result.ActivityResult
import app.tauri.annotation.ActivityCallback
import app.tauri.annotation.Command
import app.tauri.annotation.InvokeArg
import app.tauri.annotation.TauriPlugin
import app.tauri.plugin.Invoke
import app.tauri.plugin.JSArray
import app.tauri.plugin.JSObject
import app.tauri.plugin.Plugin
import java.io.FileNotFoundException

@InvokeArg
class UriArgs {
    lateinit var uri: String
}

@TauriPlugin
class SafPlugin(private val activity: Activity) : Plugin(activity) {
    private val readWrite =
        Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_WRITE_URI_PERMISSION
    private val columns = arrayOf(
        Document.COLUMN_DOCUMENT_ID,
        Document.COLUMN_DISPLAY_NAME,
        Document.COLUMN_MIME_TYPE,
        Document.COLUMN_SIZE,
        Document.COLUMN_LAST_MODIFIED,
    )

    @Command
    fun pickDir(invoke: Invoke) {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT_TREE)
        intent.addFlags(readWrite or Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION)
        startActivityForResult(invoke, intent, "pickDirResult")
    }

    @ActivityCallback
    fun pickDirResult(invoke: Invoke, result: ActivityResult) {
        val picked = JSObject()
        val uri = result.data?.data
        if (result.resultCode != Activity.RESULT_OK || uri == null) {
            picked.put("uri", null)
            picked.put("name", null)
            invoke.resolve(picked)
            return
        }
        guard(invoke) {
            activity.contentResolver.takePersistableUriPermission(uri, readWrite)
            picked.put("uri", uri.toString())
            picked.put("name", DocumentsContract.getTreeDocumentId(uri))
            picked
        }
    }

    @Command
    fun listDir(invoke: Invoke) = guard(invoke) {
        val tree = Uri.parse(invoke.parseArgs(UriArgs::class.java).uri)
        val treeId = DocumentsContract.getTreeDocumentId(tree)
        val children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, treeId)
        val entries = JSArray()
        val cursor = activity.contentResolver.query(children, columns, null, null, null)
            ?: throw FileNotFoundException("no directory")
        cursor.use { readEntries(tree, it, entries) }
        JSObject().apply { put("entries", entries) }
    }

    private fun readEntries(tree: Uri, cursor: Cursor, entries: JSArray) {
        while (cursor.moveToNext()) {
            if (cursor.getString(2) == Document.MIME_TYPE_DIR) continue
            val entry = JSObject()
            val document = DocumentsContract.buildDocumentUriUsingTree(tree, cursor.getString(0))
            entry.put("uri", document.toString())
            entry.put("name", cursor.getString(1))
            entry.put("size", cursor.getLong(3))
            entry.put("modified", cursor.getLong(4))
            entries.put(entry)
        }
    }

    @Command
    fun openFd(invoke: Invoke) = guard(invoke) {
        val uri = Uri.parse(invoke.parseArgs(UriArgs::class.java).uri)
        val descriptor = activity.contentResolver.openFileDescriptor(uri, "r")
            ?: throw FileNotFoundException("no descriptor")
        JSObject().apply { put("fd", descriptor.detachFd()) }
    }

    @Command
    fun delete(invoke: Invoke) = guard(invoke) {
        val uri = Uri.parse(invoke.parseArgs(UriArgs::class.java).uri)
        if (!DocumentsContract.deleteDocument(activity.contentResolver, uri)) {
            throw FileNotFoundException("not deleted")
        }
        JSObject()
    }

    @Command
    fun persisted(invoke: Invoke) = guard(invoke) {
        val uris = JSArray()
        activity.contentResolver.persistedUriPermissions.forEach { uris.put(it.uri.toString()) }
        JSObject().apply { put("uris", uris) }
    }

    @Command
    fun release(invoke: Invoke) = guard(invoke) {
        val uri = Uri.parse(invoke.parseArgs(UriArgs::class.java).uri)
        activity.contentResolver.releasePersistableUriPermission(uri, readWrite)
        JSObject()
    }

    @Command
    fun displayName(invoke: Invoke) = guard(invoke) {
        val uri = Uri.parse(invoke.parseArgs(UriArgs::class.java).uri)
        JSObject().apply { put("name", DocumentsContract.getTreeDocumentId(uri)) }
    }

    private fun guard(invoke: Invoke, body: () -> JSObject) {
        try {
            invoke.resolve(body())
        } catch (error: SecurityException) {
            invoke.reject(error.message, "ACCESS_DENIED")
        } catch (error: FileNotFoundException) {
            invoke.reject(error.message, "FILE_NOT_FOUND")
        } catch (error: IllegalArgumentException) {
            invoke.reject(error.message, "FILE_NOT_FOUND")
        } catch (error: Exception) {
            invoke.reject(error.message, "IO_FAILED")
        }
    }
}
