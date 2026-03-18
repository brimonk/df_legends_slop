#define COMMON_IMPLEMENTATION
#include "common.h"

#include <libxml/parser.h>
#include <libxml/tree.h>

void print_node(xmlNode *node)
{
    for (xmlNode *curr = node; curr; curr = curr->next) {
        if (curr->type == XML_ELEMENT_NODE) {
            printf("Element: %s\n", curr->name);

            for (xmlAttr *attr = curr->properties; attr; attr = attr->next) {
                xmlChar *value = xmlNodeListGetString(curr->doc, attr->children, 1);
                printf("  Attribute: %s = %s\n", attr->name, value);
                xmlFree(value);
            }
        } else if (curr->type == XML_TEXT_NODE && curr->content) {
            if (xmlStrlen(curr->content) > 1) {
                printf("  Text: %s\n", curr->content);
            }
        }

        print_node(curr->children);
    }
}

int main(int argc, char **argv)
{
    const char *filename = argv[1];

    xmlInitParser();

    xmlDoc *doc = xmlReadFile(filename, NULL, 0);
    if (doc == NULL) {
        fprintf(stderr, "Couldn't parse '%s'\n", filename);
        exit(1);
    }

    xmlNode *root = xmlDocGetRootElement(doc);
    if (root == NULL) {
        fprintf(stderr, "Empty document\n");
        xmlFreeDoc(doc);
        exit(1);
    }

    print_node(root);

    xmlFreeDoc(doc);

    xmlCleanupParser();
}
