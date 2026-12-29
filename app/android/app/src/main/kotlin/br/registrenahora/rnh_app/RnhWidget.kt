package br.registrenahora.rnh_app

import android.app.PendingIntent
import android.appwidget.AppWidgetManager
import android.appwidget.AppWidgetProvider
import android.content.Context
import android.content.Intent
import android.widget.RemoteViews

// Widget da tela inicial: só atalho, sem dado sensível.
// Tocar abre o app (que pede a senha se estiver bloqueado).
class RnhWidget : AppWidgetProvider() {
    override fun onUpdate(
        context: Context,
        manager: AppWidgetManager,
        ids: IntArray
    ) {
        for (id in ids) {
            val views = RemoteViews(context.packageName, R.layout.rnh_widget)
            val intent = Intent(context, MainActivity::class.java)
            val pendente = PendingIntent.getActivity(
                context, 0, intent,
                PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
            )
            views.setOnClickPendingIntent(R.id.rnh_widget_botao, pendente)
            manager.updateAppWidget(id, views)
        }
    }
}
