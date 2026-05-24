#include <gtk/gtk.h>
#include <stdlib.h>


#define PROG_METHODE1  "./untitled3"
#define PROG_METHODE2  ""


static void lancer_programme(const char *chemin, GtkWidget *fenetre_parent)
{
    GError  *erreur = NULL;
    gchar   *argv[] = { (gchar *)chemin, NULL };

    gboolean ok = g_spawn_async(NULL, argv, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, &erreur);

    if (!ok) {
        GtkWidget *dialog = gtk_message_dialog_new(
            GTK_WINDOW(fenetre_parent),
            GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_CLOSE,
            "Impossible de lancer :\n%s\n\n%s",
            chemin,
            erreur->message);
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        g_error_free(erreur);
    }
}

static void on_btn_methode1(GtkWidget *widget, gpointer data)
{
    (void)widget; 
    lancer_programme(PROG_METHODE1, GTK_WIDGET(data));
}

static void on_btn_methode2(GtkWidget *widget, gpointer data)
{
    (void)widget; 
    lancer_programme(PROG_METHODE2, GTK_WIDGET(data));
}


static const gchar *CSS =
    "window {"
    "  background-color: #1a1d2e;"
    "}"
    ".titre {"
    "  font-size: 50px;"
    "  font-weight: bold;"
    "  color: #e8eaf6;"
    "}"
    ".sous-titre {"
    "  font-size: 20px;"
    "  color: #7986cb;"
    "}"
    
    ".btn-methode {"
    "  background-image: none;"
    "  background-color: #2d3154;"
    "  color: #9fa8da;"
    "  border-radius: 12px;"
    "  border: 2px solid #3a3f6e;"
    "  padding: 20px 28px;"
    "  font-size: 20px;"
    "  font-weight: bold;"
    "  min-width: 200px;"    
    "  min-height: 120px;"  
    "}"
    ".btn-methode:hover {"
    "  background-color: #373d6e;"
    "  color: #c5cae9;"
    "  border-color: #5c6bc0;"
    "}"
    ".btn-methode:active {"
    "  background-color: #3949ab;"
    "  color: #ffffff;"
    "}"
    ".statut {"
    "  font-size: 20px;"
    "  color: #80cbc4;"
    "  font-style: italic;"
    "}";

static void appliquer_css(void)
{
    GtkCssProvider *fournisseur = gtk_css_provider_new();
    gtk_css_provider_load_from_data(fournisseur, CSS, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(fournisseur),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(fournisseur);
}


static GtkWidget *creer_bouton(const char *icone, const char *nom, const char *description)
{
    GtkWidget *btn  = gtk_button_new();
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 6);

    /* Icône agrandie */
    GtkWidget    *lbl_icone = gtk_label_new(icone);
    PangoAttrList *attrs    = pango_attr_list_new();
    pango_attr_list_insert(attrs, pango_attr_scale_new(2.2));
    gtk_label_set_attributes(GTK_LABEL(lbl_icone), attrs);
    pango_attr_list_unref(attrs);

    GtkWidget *lbl_nom  = gtk_label_new(nom);
    GtkWidget *lbl_desc = gtk_label_new(description);
    gtk_widget_set_opacity(lbl_desc, 0.60);

    gtk_box_pack_start(GTK_BOX(vbox), lbl_icone, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), lbl_nom,   FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(vbox), lbl_desc,  FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(btn), vbox);

    gtk_style_context_add_class(
        gtk_widget_get_style_context(btn), "btn-methode");

    return btn;
}


int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);
    appliquer_css();

    
    GtkWidget *fenetre = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(fenetre),
                         "Application de mesure de chaine d'énergie d'une RAM");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 1920, 1080);
    gtk_window_set_resizable(GTK_WINDOW(fenetre), FALSE);
    gtk_window_set_position(GTK_WINDOW(fenetre), GTK_WIN_POS_CENTER);
    g_signal_connect(fenetre, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 36);
    gtk_container_add(GTK_CONTAINER(fenetre), vbox);

    /* Titre */
    GtkWidget *lbl_titre = gtk_label_new("MESURE PHYSIQUE");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(lbl_titre), "titre");
    gtk_box_pack_start(GTK_BOX(vbox), lbl_titre, FALSE, FALSE, 0);

    /* Soustitre */
    GtkWidget *lbl_ss = gtk_label_new(
        "Choisissez une méthode pour mesurer la consommation de la RAM");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(lbl_ss), "sous-titre");
    gtk_box_pack_start(GTK_BOX(vbox), lbl_ss, FALSE, FALSE, 0);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 50);
    gtk_widget_set_halign(hbox, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, TRUE, FALSE, 0);

    /* bouton methode 1*/
    GtkWidget *btn1 = creer_bouton("☝", "Méthode 1", "Temps Réel");
    g_signal_connect(btn1, "clicked",
                     G_CALLBACK(on_btn_methode1), fenetre);
    gtk_box_pack_start(GTK_BOX(hbox), btn1, FALSE, FALSE, 0);

    /* bouton methode 2*/
    GtkWidget *btn2 = creer_bouton("✌", "Méthode 2", "Min-Max");
    g_signal_connect(btn2, "clicked",
                     G_CALLBACK(on_btn_methode2), fenetre);
    gtk_box_pack_start(GTK_BOX(hbox), btn2, FALSE, FALSE, 0);

    /* separateur et statut */
    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *lbl_statut = gtk_label_new(
        "Cliquer sur un bouton lance le programme correspondant");
    gtk_style_context_add_class(
        gtk_widget_get_style_context(lbl_statut), "statut");
    gtk_box_pack_start(GTK_BOX(vbox), lbl_statut, FALSE, FALSE, 0);

    
    gtk_widget_show_all(fenetre);
    gtk_main();

    return 0;
}