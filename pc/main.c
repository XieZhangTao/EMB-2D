/*============================ INCLUDES ======================================*/
#include "emb_2d.h"
#include "emb_2d_monitor.h"

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  Create the demo scene and run the display scheduler.
 */
int main(void)
{
    emb_2d_init();
    emb_2d_display_t *ptDisplay = emb_2d_monitor0_init();
    if(NULL == ptDisplay)
    {
        return 1;
    }

    emb_2d_widget_t *ptScreen = emb_2d_display_get_default_root();
    emb_2d_widget_create(button, ptScreen){
        _->size.width         = 40;
        _->size.height        = 40;
        _->align              = EMB_2D_ALIGN_CENTER;
        _->background.color   = 0xFFFF;
        _->background.opacity = 255;
        _->background.radius  = 10;
    };

    while(1)
    {
        emb_2d_scheduler_step(ptDisplay);
    }
}
