using QuestStudio.Tree_Extensions;
namespace QuestStudio
{
  partial class TreeForm
  {
    /// <summary>
    /// Required designer variable.
    /// </summary>
    private System.ComponentModel.IContainer components = null;

    /// <summary>
    /// Clean up any resources being used.
    /// </summary>
    /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
    protected override void Dispose( bool disposing )
    {
      if (disposing && (components != null))
      {
        components.Dispose( );
      }
      base.Dispose(disposing);
    }

    #region Windows Form Designer generated code

    /// <summary>
    /// Required method for Designer support - do not modify
    /// the contents of this method with the code editor.
    /// </summary>
    private void InitializeComponent()
    {
            this.components = new System.ComponentModel.Container();
            System.Windows.Forms.DataGridViewCellStyle dataGridViewCellStyle1 = new System.Windows.Forms.DataGridViewCellStyle();
            System.Windows.Forms.DataGridViewCellStyle dataGridViewCellStyle2 = new System.Windows.Forms.DataGridViewCellStyle();
            System.Windows.Forms.DataGridViewCellStyle dataGridViewCellStyle3 = new System.Windows.Forms.DataGridViewCellStyle();
            System.Windows.Forms.DataGridViewCellStyle dataGridViewCellStyle4 = new System.Windows.Forms.DataGridViewCellStyle();
            System.Windows.Forms.DataGridViewCellStyle dataGridViewCellStyle5 = new System.Windows.Forms.DataGridViewCellStyle();
            System.Windows.Forms.DataGridViewCellStyle dataGridViewCellStyle6 = new System.Windows.Forms.DataGridViewCellStyle();
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(TreeForm));
            this.splitContainer1 = new System.Windows.Forms.SplitContainer();
            this.treeView1 = new QuestStudio.Tree_Extensions.TreeLE();
            this.gridSplitter = new System.Windows.Forms.SplitContainer();
            this.gridCondition = new System.Windows.Forms.DataGridView();
            this.gridReward = new System.Windows.Forms.DataGridView();
            this.statusStrip1 = new System.Windows.Forms.StatusStrip();
            this.toolStripStatusLabel1 = new System.Windows.Forms.ToolStripStatusLabel();
            this.toolStripStatusLabel2 = new System.Windows.Forms.ToolStripStatusLabel();
            this.testToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.menuStrip1 = new System.Windows.Forms.MenuStrip();
            this.testToolStripMenuItem1 = new System.Windows.Forms.ToolStripMenuItem();
            this.newToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.openToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.saveToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.saveAsToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator2 = new System.Windows.Forms.ToolStripSeparator();
            this.searchTriggerToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator3 = new System.Windows.Forms.ToolStripSeparator();
            this.exitToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.editToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.undoToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.redoToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator9 = new System.Windows.Forms.ToolStripSeparator();
            this.cutToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.copyToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.pasteToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.clearToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.selectAllToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator1 = new System.Windows.Forms.ToolStripSeparator();
            this.insertMultipleRowsToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.removeMultipleRosToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolsToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.searchDuplicateTriggersToolStripMenuItem1 = new System.Windows.Forms.ToolStripMenuItem();
            this.convertStringToHashToolStripMenuItem1 = new System.Windows.Forms.ToolStripMenuItem();
            this.dumpHashesToFileToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.viewToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.autosizeColumnsToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator4 = new System.Windows.Forms.ToolStripSeparator();
            this.aboutToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.mnuTrigger = new System.Windows.Forms.ContextMenuStrip(this.components);
            this.copyTriggerToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.deleteTriggerToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator7 = new System.Windows.Forms.ToolStripSeparator();
            this.opt_mnuTrigger_AddCondition = new System.Windows.Forms.ToolStripMenuItem();
            this.opt_mnuTrigger_AddReward = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator6 = new System.Windows.Forms.ToolStripSeparator();
            this.opt_mnuTrigger_up = new System.Windows.Forms.ToolStripMenuItem();
            this.opt_mnuTrigger_down = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator5 = new System.Windows.Forms.ToolStripSeparator();
            this.checkNextToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.mnuFile = new System.Windows.Forms.ContextMenuStrip(this.components);
            this.opt_mnuFile_AddBlock = new System.Windows.Forms.ToolStripMenuItem();
            this.mnuBlock = new System.Windows.Forms.ContextMenuStrip(this.components);
            this.copyBlockToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.deleteBlockToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.toolStripSeparator8 = new System.Windows.Forms.ToolStripSeparator();
            this.opt_mnuBlock_AddTriggers = new System.Windows.Forms.ToolStripMenuItem();
            this.pasteTriggerToolStripMenuItem = new System.Windows.Forms.ToolStripMenuItem();
            this.abcToolStripMenuItem1 = new System.Windows.Forms.ToolStripMenuItem();
            this.splitContainer1.Panel1.SuspendLayout();
            this.splitContainer1.Panel2.SuspendLayout();
            this.splitContainer1.SuspendLayout();
            this.gridSplitter.Panel1.SuspendLayout();
            this.gridSplitter.Panel2.SuspendLayout();
            this.gridSplitter.SuspendLayout();
            ((System.ComponentModel.ISupportInitialize)(this.gridCondition)).BeginInit();
            ((System.ComponentModel.ISupportInitialize)(this.gridReward)).BeginInit();
            this.statusStrip1.SuspendLayout();
            this.menuStrip1.SuspendLayout();
            this.mnuTrigger.SuspendLayout();
            this.mnuFile.SuspendLayout();
            this.mnuBlock.SuspendLayout();
            this.SuspendLayout();
            // 
            // splitContainer1
            // 
            this.splitContainer1.Dock = System.Windows.Forms.DockStyle.Fill;
            this.splitContainer1.Location = new System.Drawing.Point(0, 24);
            this.splitContainer1.Name = "splitContainer1";
            // 
            // splitContainer1.Panel1
            // 
            this.splitContainer1.Panel1.Controls.Add(this.treeView1);
            this.splitContainer1.Panel1MinSize = 150;
            // 
            // splitContainer1.Panel2
            // 
            this.splitContainer1.Panel2.Controls.Add(this.gridSplitter);
            this.splitContainer1.Size = new System.Drawing.Size(708, 441);
            this.splitContainer1.SplitterDistance = 198;
            this.splitContainer1.TabIndex = 14;
            // 
            // treeView1
            // 
            this.treeView1.Dock = System.Windows.Forms.DockStyle.Fill;
            this.treeView1.HideSelection = false;
            this.treeView1.LabelEdit = true;
            this.treeView1.Location = new System.Drawing.Point(0, 0);
            this.treeView1.Name = "treeView1";
            this.treeView1.ShowNodeToolTips = true;
            this.treeView1.Size = new System.Drawing.Size(198, 441);
            this.treeView1.TabIndex = 0;
            this.treeView1.BeforeLabelEdit += new System.Windows.Forms.NodeLabelEditEventHandler(this.treeView1_BeforeLabelEdit);
            this.treeView1.BeforeCheck += new System.Windows.Forms.TreeViewCancelEventHandler(this.treeView1_BeforeCheck);
            this.treeView1.AfterCheck += new System.Windows.Forms.TreeViewEventHandler(this.treeView1_AfterCheck);
            this.treeView1.AfterExpand += new System.Windows.Forms.TreeViewEventHandler(this.treeView1_AfterExpand);
            this.treeView1.AfterSelect += new System.Windows.Forms.TreeViewEventHandler(this.treeView1_AfterSelect);
            this.treeView1.NodeMouseClick += new System.Windows.Forms.TreeNodeMouseClickEventHandler(this.treeView1_NodeMouseClick);
            this.treeView1.NodeMouseDoubleClick += new System.Windows.Forms.TreeNodeMouseClickEventHandler(this.treeView1_NodeMouseDoubleClick);
            // 
            // gridSplitter
            // 
            this.gridSplitter.Dock = System.Windows.Forms.DockStyle.Fill;
            this.gridSplitter.Location = new System.Drawing.Point(0, 0);
            this.gridSplitter.Name = "gridSplitter";
            this.gridSplitter.Orientation = System.Windows.Forms.Orientation.Horizontal;
            // 
            // gridSplitter.Panel1
            // 
            this.gridSplitter.Panel1.Controls.Add(this.gridCondition);
            // 
            // gridSplitter.Panel2
            // 
            this.gridSplitter.Panel2.Controls.Add(this.gridReward);
            this.gridSplitter.Panel2.Controls.Add(this.statusStrip1);
            this.gridSplitter.Size = new System.Drawing.Size(506, 441);
            this.gridSplitter.SplitterDistance = 204;
            this.gridSplitter.TabIndex = 5;
            // 
            // gridCondition
            // 
            this.gridCondition.AllowUserToAddRows = false;
            this.gridCondition.AllowUserToDeleteRows = false;
            this.gridCondition.AutoSizeColumnsMode = System.Windows.Forms.DataGridViewAutoSizeColumnsMode.AllCells;
            this.gridCondition.BackgroundColor = System.Drawing.SystemColors.ControlLightLight;
            this.gridCondition.ClipboardCopyMode = System.Windows.Forms.DataGridViewClipboardCopyMode.EnableWithoutHeaderText;
            this.gridCondition.ColumnHeadersBorderStyle = System.Windows.Forms.DataGridViewHeaderBorderStyle.Single;
            dataGridViewCellStyle1.Alignment = System.Windows.Forms.DataGridViewContentAlignment.MiddleCenter;
            dataGridViewCellStyle1.BackColor = System.Drawing.SystemColors.Control;
            dataGridViewCellStyle1.Font = new System.Drawing.Font("Verdana", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            dataGridViewCellStyle1.ForeColor = System.Drawing.SystemColors.WindowText;
            dataGridViewCellStyle1.Padding = new System.Windows.Forms.Padding(2);
            dataGridViewCellStyle1.SelectionBackColor = System.Drawing.SystemColors.Highlight;
            dataGridViewCellStyle1.SelectionForeColor = System.Drawing.SystemColors.HighlightText;
            dataGridViewCellStyle1.WrapMode = System.Windows.Forms.DataGridViewTriState.True;
            this.gridCondition.ColumnHeadersDefaultCellStyle = dataGridViewCellStyle1;
            this.gridCondition.ColumnHeadersHeightSizeMode = System.Windows.Forms.DataGridViewColumnHeadersHeightSizeMode.AutoSize;
            dataGridViewCellStyle2.Alignment = System.Windows.Forms.DataGridViewContentAlignment.MiddleCenter;
            dataGridViewCellStyle2.BackColor = System.Drawing.SystemColors.Window;
            dataGridViewCellStyle2.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            dataGridViewCellStyle2.ForeColor = System.Drawing.SystemColors.ControlText;
            dataGridViewCellStyle2.SelectionBackColor = System.Drawing.SystemColors.Highlight;
            dataGridViewCellStyle2.SelectionForeColor = System.Drawing.SystemColors.HighlightText;
            dataGridViewCellStyle2.WrapMode = System.Windows.Forms.DataGridViewTriState.False;
            this.gridCondition.DefaultCellStyle = dataGridViewCellStyle2;
            this.gridCondition.Dock = System.Windows.Forms.DockStyle.Fill;
            this.gridCondition.EnableHeadersVisualStyles = false;
            this.gridCondition.GridColor = System.Drawing.SystemColors.ControlLight;
            this.gridCondition.Location = new System.Drawing.Point(0, 0);
            this.gridCondition.Name = "gridCondition";
            dataGridViewCellStyle3.Alignment = System.Windows.Forms.DataGridViewContentAlignment.MiddleCenter;
            dataGridViewCellStyle3.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(236)))), ((int)(((byte)(233)))), ((int)(((byte)(216)))));
            dataGridViewCellStyle3.Font = new System.Drawing.Font("Verdana", 7.5F, System.Drawing.FontStyle.Bold);
            dataGridViewCellStyle3.ForeColor = System.Drawing.SystemColors.WindowText;
            dataGridViewCellStyle3.SelectionBackColor = System.Drawing.SystemColors.Highlight;
            dataGridViewCellStyle3.SelectionForeColor = System.Drawing.SystemColors.HighlightText;
            dataGridViewCellStyle3.WrapMode = System.Windows.Forms.DataGridViewTriState.True;
            this.gridCondition.RowHeadersDefaultCellStyle = dataGridViewCellStyle3;
            this.gridCondition.ShowEditingIcon = false;
            this.gridCondition.Size = new System.Drawing.Size(506, 204);
            this.gridCondition.TabIndex = 4;
            this.gridCondition.CellContentDoubleClick += new System.Windows.Forms.DataGridViewCellEventHandler(this.grid_CellContentDoubleClick);
            this.gridCondition.CellDoubleClick += new System.Windows.Forms.DataGridViewCellEventHandler(this.grid_CellContentDoubleClick);
            this.gridCondition.CellEnter += new System.Windows.Forms.DataGridViewCellEventHandler(this.dataGridView1_CellEnter);
            this.gridCondition.CellLeave += new System.Windows.Forms.DataGridViewCellEventHandler(this.dataGridView1_CellLeave);
            this.gridCondition.CellPainting += new System.Windows.Forms.DataGridViewCellPaintingEventHandler(this.dataGridView1_CellPainting);
            this.gridCondition.CellValueChanged += new System.Windows.Forms.DataGridViewCellEventHandler(this.grid_CellValueChanged);
            this.gridCondition.DataError += new System.Windows.Forms.DataGridViewDataErrorEventHandler(this.grid_DataError);
            this.gridCondition.RowsAdded += new System.Windows.Forms.DataGridViewRowsAddedEventHandler(this.grid_RowsAdded);
            this.gridCondition.KeyDown += new System.Windows.Forms.KeyEventHandler(this.grid_KeyDown);
            // 
            // gridReward
            // 
            this.gridReward.AllowUserToAddRows = false;
            this.gridReward.AllowUserToDeleteRows = false;
            this.gridReward.AutoSizeColumnsMode = System.Windows.Forms.DataGridViewAutoSizeColumnsMode.AllCells;
            this.gridReward.BackgroundColor = System.Drawing.SystemColors.ControlLightLight;
            this.gridReward.ClipboardCopyMode = System.Windows.Forms.DataGridViewClipboardCopyMode.EnableWithoutHeaderText;
            this.gridReward.ColumnHeadersBorderStyle = System.Windows.Forms.DataGridViewHeaderBorderStyle.Single;
            dataGridViewCellStyle4.Alignment = System.Windows.Forms.DataGridViewContentAlignment.MiddleCenter;
            dataGridViewCellStyle4.BackColor = System.Drawing.SystemColors.Control;
            dataGridViewCellStyle4.Font = new System.Drawing.Font("Verdana", 8.25F, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            dataGridViewCellStyle4.ForeColor = System.Drawing.SystemColors.WindowText;
            dataGridViewCellStyle4.Padding = new System.Windows.Forms.Padding(2);
            dataGridViewCellStyle4.SelectionBackColor = System.Drawing.SystemColors.Highlight;
            dataGridViewCellStyle4.SelectionForeColor = System.Drawing.SystemColors.HighlightText;
            dataGridViewCellStyle4.WrapMode = System.Windows.Forms.DataGridViewTriState.True;
            this.gridReward.ColumnHeadersDefaultCellStyle = dataGridViewCellStyle4;
            this.gridReward.ColumnHeadersHeightSizeMode = System.Windows.Forms.DataGridViewColumnHeadersHeightSizeMode.AutoSize;
            dataGridViewCellStyle5.Alignment = System.Windows.Forms.DataGridViewContentAlignment.MiddleCenter;
            dataGridViewCellStyle5.BackColor = System.Drawing.SystemColors.Window;
            dataGridViewCellStyle5.Font = new System.Drawing.Font("Microsoft Sans Serif", 8.25F, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, ((byte)(0)));
            dataGridViewCellStyle5.ForeColor = System.Drawing.SystemColors.ControlText;
            dataGridViewCellStyle5.SelectionBackColor = System.Drawing.SystemColors.Highlight;
            dataGridViewCellStyle5.SelectionForeColor = System.Drawing.SystemColors.HighlightText;
            dataGridViewCellStyle5.WrapMode = System.Windows.Forms.DataGridViewTriState.False;
            this.gridReward.DefaultCellStyle = dataGridViewCellStyle5;
            this.gridReward.Dock = System.Windows.Forms.DockStyle.Fill;
            this.gridReward.EnableHeadersVisualStyles = false;
            this.gridReward.GridColor = System.Drawing.SystemColors.ControlLight;
            this.gridReward.Location = new System.Drawing.Point(0, 0);
            this.gridReward.Name = "gridReward";
            dataGridViewCellStyle6.Alignment = System.Windows.Forms.DataGridViewContentAlignment.MiddleCenter;
            dataGridViewCellStyle6.BackColor = System.Drawing.Color.FromArgb(((int)(((byte)(236)))), ((int)(((byte)(233)))), ((int)(((byte)(216)))));
            dataGridViewCellStyle6.Font = new System.Drawing.Font("Verdana", 7.5F, System.Drawing.FontStyle.Bold);
            dataGridViewCellStyle6.ForeColor = System.Drawing.SystemColors.WindowText;
            dataGridViewCellStyle6.SelectionBackColor = System.Drawing.SystemColors.Highlight;
            dataGridViewCellStyle6.SelectionForeColor = System.Drawing.SystemColors.HighlightText;
            dataGridViewCellStyle6.WrapMode = System.Windows.Forms.DataGridViewTriState.True;
            this.gridReward.RowHeadersDefaultCellStyle = dataGridViewCellStyle6;
            this.gridReward.ShowEditingIcon = false;
            this.gridReward.Size = new System.Drawing.Size(506, 211);
            this.gridReward.TabIndex = 5;
            this.gridReward.CellContentDoubleClick += new System.Windows.Forms.DataGridViewCellEventHandler(this.grid_CellContentDoubleClick);
            this.gridReward.CellDoubleClick += new System.Windows.Forms.DataGridViewCellEventHandler(this.grid_CellContentDoubleClick);
            this.gridReward.CellEnter += new System.Windows.Forms.DataGridViewCellEventHandler(this.dataGridView1_CellEnter);
            this.gridReward.CellLeave += new System.Windows.Forms.DataGridViewCellEventHandler(this.dataGridView1_CellLeave);
            this.gridReward.CellPainting += new System.Windows.Forms.DataGridViewCellPaintingEventHandler(this.dataGridView1_CellPainting);
            this.gridReward.CellValueChanged += new System.Windows.Forms.DataGridViewCellEventHandler(this.grid_CellValueChanged);
            this.gridReward.DataError += new System.Windows.Forms.DataGridViewDataErrorEventHandler(this.grid_DataError);
            this.gridReward.RowsAdded += new System.Windows.Forms.DataGridViewRowsAddedEventHandler(this.grid_RowsAdded);
            this.gridReward.KeyDown += new System.Windows.Forms.KeyEventHandler(this.grid_KeyDown);
            // 
            // statusStrip1
            // 
            this.statusStrip1.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.toolStripStatusLabel1,
            this.toolStripStatusLabel2});
            this.statusStrip1.Location = new System.Drawing.Point(0, 211);
            this.statusStrip1.Name = "statusStrip1";
            this.statusStrip1.Size = new System.Drawing.Size(506, 22);
            this.statusStrip1.TabIndex = 6;
            this.statusStrip1.Text = "statusStrip1";
            // 
            // toolStripStatusLabel1
            // 
            this.toolStripStatusLabel1.Name = "toolStripStatusLabel1";
            this.toolStripStatusLabel1.Size = new System.Drawing.Size(38, 17);
            this.toolStripStatusLabel1.Text = "label1";
            this.toolStripStatusLabel1.Click += new System.EventHandler(this.toolStripStatusLabel1_Click);
            // 
            // toolStripStatusLabel2
            // 
            this.toolStripStatusLabel2.Name = "toolStripStatusLabel2";
            this.toolStripStatusLabel2.Size = new System.Drawing.Size(453, 17);
            this.toolStripStatusLabel2.Spring = true;
            this.toolStripStatusLabel2.Text = "label2";
            this.toolStripStatusLabel2.TextAlign = System.Drawing.ContentAlignment.MiddleRight;
            // 
            // testToolStripMenuItem
            // 
            this.testToolStripMenuItem.Name = "testToolStripMenuItem";
            this.testToolStripMenuItem.Size = new System.Drawing.Size(38, 20);
            this.testToolStripMenuItem.Text = "test";
            // 
            // menuStrip1
            // 
            this.menuStrip1.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.testToolStripMenuItem1,
            this.editToolStripMenuItem,
            this.toolsToolStripMenuItem});
            this.menuStrip1.Location = new System.Drawing.Point(0, 0);
            this.menuStrip1.Name = "menuStrip1";
            this.menuStrip1.Size = new System.Drawing.Size(708, 24);
            this.menuStrip1.TabIndex = 15;
            this.menuStrip1.Text = "menuStrip1";
            // 
            // testToolStripMenuItem1
            // 
            this.testToolStripMenuItem1.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.newToolStripMenuItem,
            this.openToolStripMenuItem,
            this.saveToolStripMenuItem,
            this.saveAsToolStripMenuItem,
            this.toolStripSeparator2,
            this.searchTriggerToolStripMenuItem,
            this.toolStripSeparator3,
            this.exitToolStripMenuItem});
            this.testToolStripMenuItem1.Name = "testToolStripMenuItem1";
            this.testToolStripMenuItem1.Size = new System.Drawing.Size(37, 20);
            this.testToolStripMenuItem1.Text = "File";
            // 
            // newToolStripMenuItem
            // 
            this.newToolStripMenuItem.Name = "newToolStripMenuItem";
            this.newToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.N)));
            this.newToolStripMenuItem.Size = new System.Drawing.Size(185, 22);
            this.newToolStripMenuItem.Text = "New";
            this.newToolStripMenuItem.Click += new System.EventHandler(this.newToolStripMenuItem_Click);
            // 
            // openToolStripMenuItem
            // 
            this.openToolStripMenuItem.Name = "openToolStripMenuItem";
            this.openToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.O)));
            this.openToolStripMenuItem.Size = new System.Drawing.Size(185, 22);
            this.openToolStripMenuItem.Text = "Open";
            this.openToolStripMenuItem.Click += new System.EventHandler(this.openToolStripMenuItem_Click_1);
            // 
            // saveToolStripMenuItem
            // 
            this.saveToolStripMenuItem.Name = "saveToolStripMenuItem";
            this.saveToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.S)));
            this.saveToolStripMenuItem.Size = new System.Drawing.Size(185, 22);
            this.saveToolStripMenuItem.Text = "Save";
            this.saveToolStripMenuItem.Click += new System.EventHandler(this.saveToolStripMenuItem_Click);
            // 
            // saveAsToolStripMenuItem
            // 
            this.saveAsToolStripMenuItem.Name = "saveAsToolStripMenuItem";
            this.saveAsToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.D)));
            this.saveAsToolStripMenuItem.Size = new System.Drawing.Size(185, 22);
            this.saveAsToolStripMenuItem.Text = "Save as..";
            this.saveAsToolStripMenuItem.Click += new System.EventHandler(this.saveAsToolStripMenuItem_Click);
            // 
            // toolStripSeparator2
            // 
            this.toolStripSeparator2.Name = "toolStripSeparator2";
            this.toolStripSeparator2.Size = new System.Drawing.Size(182, 6);
            // 
            // searchTriggerToolStripMenuItem
            // 
            this.searchTriggerToolStripMenuItem.Name = "searchTriggerToolStripMenuItem";
            this.searchTriggerToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.F)));
            this.searchTriggerToolStripMenuItem.Size = new System.Drawing.Size(185, 22);
            this.searchTriggerToolStripMenuItem.Text = "Search node..";
            this.searchTriggerToolStripMenuItem.Click += new System.EventHandler(this.searchTriggerToolStripMenuItem_Click);
            // 
            // toolStripSeparator3
            // 
            this.toolStripSeparator3.Name = "toolStripSeparator3";
            this.toolStripSeparator3.Size = new System.Drawing.Size(182, 6);
            // 
            // exitToolStripMenuItem
            // 
            this.exitToolStripMenuItem.Name = "exitToolStripMenuItem";
            this.exitToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Alt | System.Windows.Forms.Keys.X)));
            this.exitToolStripMenuItem.Size = new System.Drawing.Size(185, 22);
            this.exitToolStripMenuItem.Text = "Exit";
            this.exitToolStripMenuItem.Click += new System.EventHandler(this.exitToolStripMenuItem_Click);
            // 
            // editToolStripMenuItem
            // 
            this.editToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.undoToolStripMenuItem,
            this.redoToolStripMenuItem,
            this.toolStripSeparator9,
            this.cutToolStripMenuItem,
            this.copyToolStripMenuItem,
            this.pasteToolStripMenuItem,
            this.clearToolStripMenuItem,
            this.selectAllToolStripMenuItem,
            this.toolStripSeparator1,
            this.insertMultipleRowsToolStripMenuItem,
            this.removeMultipleRosToolStripMenuItem});
            this.editToolStripMenuItem.Name = "editToolStripMenuItem";
            this.editToolStripMenuItem.Size = new System.Drawing.Size(39, 20);
            this.editToolStripMenuItem.Text = "Edit";
            // 
            // undoToolStripMenuItem
            // 
            this.undoToolStripMenuItem.Enabled = false;
            this.undoToolStripMenuItem.Name = "undoToolStripMenuItem";
            this.undoToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.Z)));
            this.undoToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.undoToolStripMenuItem.Text = "Undo";
            this.undoToolStripMenuItem.Click += new System.EventHandler(this.undoToolStripMenuItem_Click);
            // 
            // redoToolStripMenuItem
            // 
            this.redoToolStripMenuItem.Enabled = false;
            this.redoToolStripMenuItem.Name = "redoToolStripMenuItem";
            this.redoToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Control | System.Windows.Forms.Keys.Y)));
            this.redoToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.redoToolStripMenuItem.Text = "Redo";
            this.redoToolStripMenuItem.Click += new System.EventHandler(this.redoToolStripMenuItem_Click);
            // 
            // toolStripSeparator9
            // 
            this.toolStripSeparator9.Name = "toolStripSeparator9";
            this.toolStripSeparator9.Size = new System.Drawing.Size(178, 6);
            // 
            // cutToolStripMenuItem
            // 
            this.cutToolStripMenuItem.Name = "cutToolStripMenuItem";
            this.cutToolStripMenuItem.ShortcutKeyDisplayString = "Ctrl-X";
            this.cutToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.cutToolStripMenuItem.Text = "Cut";
            // 
            // copyToolStripMenuItem
            // 
            this.copyToolStripMenuItem.Name = "copyToolStripMenuItem";
            this.copyToolStripMenuItem.ShortcutKeyDisplayString = "Ctrl-C";
            this.copyToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.copyToolStripMenuItem.Text = "Copy";
            // 
            // pasteToolStripMenuItem
            // 
            this.pasteToolStripMenuItem.Name = "pasteToolStripMenuItem";
            this.pasteToolStripMenuItem.ShortcutKeyDisplayString = "Ctrl-V";
            this.pasteToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.pasteToolStripMenuItem.Text = "Paste";
            // 
            // clearToolStripMenuItem
            // 
            this.clearToolStripMenuItem.Name = "clearToolStripMenuItem";
            this.clearToolStripMenuItem.ShortcutKeyDisplayString = "Del";
            this.clearToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.clearToolStripMenuItem.Text = "Clear";
            // 
            // selectAllToolStripMenuItem
            // 
            this.selectAllToolStripMenuItem.Name = "selectAllToolStripMenuItem";
            this.selectAllToolStripMenuItem.ShortcutKeyDisplayString = "Ctrl-A";
            this.selectAllToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.selectAllToolStripMenuItem.Text = "Select all";
            this.selectAllToolStripMenuItem.Click += new System.EventHandler(this.selectAllToolStripMenuItem_Click);
            // 
            // toolStripSeparator1
            // 
            this.toolStripSeparator1.Name = "toolStripSeparator1";
            this.toolStripSeparator1.Size = new System.Drawing.Size(178, 6);
            // 
            // insertMultipleRowsToolStripMenuItem
            // 
            this.insertMultipleRowsToolStripMenuItem.Name = "insertMultipleRowsToolStripMenuItem";
            this.insertMultipleRowsToolStripMenuItem.ShortcutKeyDisplayString = "Ctrl-Add";
            this.insertMultipleRowsToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.insertMultipleRowsToolStripMenuItem.Text = "Insert row";
            this.insertMultipleRowsToolStripMenuItem.Click += new System.EventHandler(this.insertMultipleRowsToolStripMenuItem_Click);
            // 
            // removeMultipleRosToolStripMenuItem
            // 
            this.removeMultipleRosToolStripMenuItem.Name = "removeMultipleRosToolStripMenuItem";
            this.removeMultipleRosToolStripMenuItem.ShortcutKeyDisplayString = "Ctrl-Sub";
            this.removeMultipleRosToolStripMenuItem.Size = new System.Drawing.Size(181, 22);
            this.removeMultipleRosToolStripMenuItem.Text = "Delete row";
            // 
            // toolsToolStripMenuItem
            // 
            this.toolsToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.searchDuplicateTriggersToolStripMenuItem1,
            this.convertStringToHashToolStripMenuItem1,
            this.dumpHashesToFileToolStripMenuItem});
            this.toolsToolStripMenuItem.Name = "toolsToolStripMenuItem";
            this.toolsToolStripMenuItem.Size = new System.Drawing.Size(48, 20);
            this.toolsToolStripMenuItem.Text = "Tools";
            // 
            // searchDuplicateTriggersToolStripMenuItem1
            // 
            this.searchDuplicateTriggersToolStripMenuItem1.Name = "searchDuplicateTriggersToolStripMenuItem1";
            this.searchDuplicateTriggersToolStripMenuItem1.Size = new System.Drawing.Size(220, 22);
            this.searchDuplicateTriggersToolStripMenuItem1.Text = "Check for duplicate triggers";
            this.searchDuplicateTriggersToolStripMenuItem1.Click += new System.EventHandler(this.searchDuplicateTriggersToolStripMenuItem1_Click);
            // 
            // convertStringToHashToolStripMenuItem1
            // 
            this.convertStringToHashToolStripMenuItem1.Name = "convertStringToHashToolStripMenuItem1";
            this.convertStringToHashToolStripMenuItem1.Size = new System.Drawing.Size(220, 22);
            this.convertStringToHashToolStripMenuItem1.Text = "Convert string to hash";
            this.convertStringToHashToolStripMenuItem1.Click += new System.EventHandler(this.convertStringToHashToolStripMenuItem1_Click);
            // 
            // dumpHashesToFileToolStripMenuItem
            // 
            this.dumpHashesToFileToolStripMenuItem.Name = "dumpHashesToFileToolStripMenuItem";
            this.dumpHashesToFileToolStripMenuItem.Size = new System.Drawing.Size(220, 22);
            this.dumpHashesToFileToolStripMenuItem.Text = "Dump hash list";
            this.dumpHashesToFileToolStripMenuItem.Click += new System.EventHandler(this.dumpHashesToFileToolStripMenuItem_Click);
            // 
            // viewToolStripMenuItem
            // 
            this.viewToolStripMenuItem.DropDownItems.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.autosizeColumnsToolStripMenuItem,
            this.toolStripSeparator4,
            this.aboutToolStripMenuItem});
            this.viewToolStripMenuItem.Name = "viewToolStripMenuItem";
            this.viewToolStripMenuItem.Size = new System.Drawing.Size(44, 20);
            this.viewToolStripMenuItem.Text = "View";
            this.viewToolStripMenuItem.Visible = false;
            // 
            // autosizeColumnsToolStripMenuItem
            // 
            this.autosizeColumnsToolStripMenuItem.Name = "autosizeColumnsToolStripMenuItem";
            this.autosizeColumnsToolStripMenuItem.ShortcutKeys = ((System.Windows.Forms.Keys)((System.Windows.Forms.Keys.Alt | System.Windows.Forms.Keys.A)));
            this.autosizeColumnsToolStripMenuItem.Size = new System.Drawing.Size(211, 22);
            this.autosizeColumnsToolStripMenuItem.Text = "Auto-size columns";
            // 
            // toolStripSeparator4
            // 
            this.toolStripSeparator4.Name = "toolStripSeparator4";
            this.toolStripSeparator4.Size = new System.Drawing.Size(208, 6);
            // 
            // aboutToolStripMenuItem
            // 
            this.aboutToolStripMenuItem.Name = "aboutToolStripMenuItem";
            this.aboutToolStripMenuItem.Size = new System.Drawing.Size(211, 22);
            this.aboutToolStripMenuItem.Text = "About";
            this.aboutToolStripMenuItem.Click += new System.EventHandler(this.aboutToolStripMenuItem_Click);
            // 
            // mnuTrigger
            // 
            this.mnuTrigger.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.copyTriggerToolStripMenuItem,
            this.deleteTriggerToolStripMenuItem,
            this.toolStripSeparator7,
            this.opt_mnuTrigger_AddCondition,
            this.opt_mnuTrigger_AddReward,
            this.toolStripSeparator6,
            this.opt_mnuTrigger_up,
            this.opt_mnuTrigger_down,
            this.toolStripSeparator5,
            this.checkNextToolStripMenuItem});
            this.mnuTrigger.Name = "mnuTrigger";
            this.mnuTrigger.Size = new System.Drawing.Size(151, 176);
            // 
            // copyTriggerToolStripMenuItem
            // 
            this.copyTriggerToolStripMenuItem.Name = "copyTriggerToolStripMenuItem";
            this.copyTriggerToolStripMenuItem.Size = new System.Drawing.Size(150, 22);
            this.copyTriggerToolStripMenuItem.Text = "Copy trigger";
            this.copyTriggerToolStripMenuItem.Click += new System.EventHandler(this.copyTriggerToolStripMenuItem_Click);
            // 
            // deleteTriggerToolStripMenuItem
            // 
            this.deleteTriggerToolStripMenuItem.Name = "deleteTriggerToolStripMenuItem";
            this.deleteTriggerToolStripMenuItem.Size = new System.Drawing.Size(150, 22);
            this.deleteTriggerToolStripMenuItem.Text = "Delete trigger";
            this.deleteTriggerToolStripMenuItem.Click += new System.EventHandler(this.deleteTriggerToolStripMenuItem_Click);
            // 
            // toolStripSeparator7
            // 
            this.toolStripSeparator7.Name = "toolStripSeparator7";
            this.toolStripSeparator7.Size = new System.Drawing.Size(147, 6);
            // 
            // opt_mnuTrigger_AddCondition
            // 
            this.opt_mnuTrigger_AddCondition.Name = "opt_mnuTrigger_AddCondition";
            this.opt_mnuTrigger_AddCondition.Size = new System.Drawing.Size(150, 22);
            this.opt_mnuTrigger_AddCondition.Text = "Add condition";
            this.opt_mnuTrigger_AddCondition.Click += new System.EventHandler(this.opt_mnuTrigger_AddCondition_Click);
            // 
            // opt_mnuTrigger_AddReward
            // 
            this.opt_mnuTrigger_AddReward.Name = "opt_mnuTrigger_AddReward";
            this.opt_mnuTrigger_AddReward.Size = new System.Drawing.Size(150, 22);
            this.opt_mnuTrigger_AddReward.Text = "Add reward";
            this.opt_mnuTrigger_AddReward.Click += new System.EventHandler(this.opt_mnuTrigger_AddReward_Click);
            // 
            // toolStripSeparator6
            // 
            this.toolStripSeparator6.Name = "toolStripSeparator6";
            this.toolStripSeparator6.Size = new System.Drawing.Size(147, 6);
            // 
            // opt_mnuTrigger_up
            // 
            this.opt_mnuTrigger_up.Name = "opt_mnuTrigger_up";
            this.opt_mnuTrigger_up.Size = new System.Drawing.Size(150, 22);
            this.opt_mnuTrigger_up.Text = "Move up";
            this.opt_mnuTrigger_up.Click += new System.EventHandler(this.opt_mnuTrigger_up_Click);
            // 
            // opt_mnuTrigger_down
            // 
            this.opt_mnuTrigger_down.Name = "opt_mnuTrigger_down";
            this.opt_mnuTrigger_down.Size = new System.Drawing.Size(150, 22);
            this.opt_mnuTrigger_down.Text = "Move down";
            this.opt_mnuTrigger_down.Click += new System.EventHandler(this.opt_mnuTrigger_down_Click);
            // 
            // toolStripSeparator5
            // 
            this.toolStripSeparator5.Name = "toolStripSeparator5";
            this.toolStripSeparator5.Size = new System.Drawing.Size(147, 6);
            // 
            // checkNextToolStripMenuItem
            // 
            this.checkNextToolStripMenuItem.Checked = true;
            this.checkNextToolStripMenuItem.CheckOnClick = true;
            this.checkNextToolStripMenuItem.CheckState = System.Windows.Forms.CheckState.Checked;
            this.checkNextToolStripMenuItem.Name = "checkNextToolStripMenuItem";
            this.checkNextToolStripMenuItem.Size = new System.Drawing.Size(150, 22);
            this.checkNextToolStripMenuItem.Text = "Check next";
            this.checkNextToolStripMenuItem.Click += new System.EventHandler(this.checkNextToolStripMenuItem_Click);
            // 
            // mnuFile
            // 
            this.mnuFile.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.opt_mnuFile_AddBlock});
            this.mnuFile.Name = "mnuTrigger";
            this.mnuFile.Size = new System.Drawing.Size(129, 26);
            // 
            // opt_mnuFile_AddBlock
            // 
            this.opt_mnuFile_AddBlock.Name = "opt_mnuFile_AddBlock";
            this.opt_mnuFile_AddBlock.Size = new System.Drawing.Size(128, 22);
            this.opt_mnuFile_AddBlock.Text = "Add block";
            this.opt_mnuFile_AddBlock.Click += new System.EventHandler(this.opt_mnuFile_AddBlock_Click);
            // 
            // mnuBlock
            // 
            this.mnuBlock.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.copyBlockToolStripMenuItem,
            this.deleteBlockToolStripMenuItem,
            this.toolStripSeparator8,
            this.opt_mnuBlock_AddTriggers,
            this.pasteTriggerToolStripMenuItem});
            this.mnuBlock.Name = "mnuTrigger";
            this.mnuBlock.Size = new System.Drawing.Size(157, 98);
            // 
            // copyBlockToolStripMenuItem
            // 
            this.copyBlockToolStripMenuItem.Name = "copyBlockToolStripMenuItem";
            this.copyBlockToolStripMenuItem.Size = new System.Drawing.Size(156, 22);
            this.copyBlockToolStripMenuItem.Text = "Duplicate block";
            this.copyBlockToolStripMenuItem.Click += new System.EventHandler(this.copyBlockToolStripMenuItem_Click);
            // 
            // deleteBlockToolStripMenuItem
            // 
            this.deleteBlockToolStripMenuItem.Name = "deleteBlockToolStripMenuItem";
            this.deleteBlockToolStripMenuItem.Size = new System.Drawing.Size(156, 22);
            this.deleteBlockToolStripMenuItem.Text = "Delete block";
            this.deleteBlockToolStripMenuItem.Click += new System.EventHandler(this.deleteBlockToolStripMenuItem_Click);
            // 
            // toolStripSeparator8
            // 
            this.toolStripSeparator8.Name = "toolStripSeparator8";
            this.toolStripSeparator8.Size = new System.Drawing.Size(153, 6);
            // 
            // opt_mnuBlock_AddTriggers
            // 
            this.opt_mnuBlock_AddTriggers.Name = "opt_mnuBlock_AddTriggers";
            this.opt_mnuBlock_AddTriggers.Size = new System.Drawing.Size(156, 22);
            this.opt_mnuBlock_AddTriggers.Text = "Add trigger";
            this.opt_mnuBlock_AddTriggers.Click += new System.EventHandler(this.addTriggerToolStripMenuItem_Click);
            // 
            // pasteTriggerToolStripMenuItem
            // 
            this.pasteTriggerToolStripMenuItem.Name = "pasteTriggerToolStripMenuItem";
            this.pasteTriggerToolStripMenuItem.Size = new System.Drawing.Size(156, 22);
            this.pasteTriggerToolStripMenuItem.Text = "Paste trigger";
            this.pasteTriggerToolStripMenuItem.Click += new System.EventHandler(this.pasteTriggerToolStripMenuItem_Click);
            // 
            // abcToolStripMenuItem1
            // 
            this.abcToolStripMenuItem1.Name = "abcToolStripMenuItem1";
            this.abcToolStripMenuItem1.Size = new System.Drawing.Size(32, 19);
            // 
            // TreeForm
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(708, 465);
            this.Controls.Add(this.splitContainer1);
            this.Controls.Add(this.menuStrip1);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.MainMenuStrip = this.menuStrip1;
            this.Name = "TreeForm";
            this.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen;
            this.Text = "iRosePH Quest Studio";
            this.FormClosed += new System.Windows.Forms.FormClosedEventHandler(this.TreeForm_FormClosed);
            this.Load += new System.EventHandler(this.TreeForm_Load);
            this.splitContainer1.Panel1.ResumeLayout(false);
            this.splitContainer1.Panel2.ResumeLayout(false);
            this.splitContainer1.ResumeLayout(false);
            this.gridSplitter.Panel1.ResumeLayout(false);
            this.gridSplitter.Panel2.ResumeLayout(false);
            this.gridSplitter.Panel2.PerformLayout();
            this.gridSplitter.ResumeLayout(false);
            ((System.ComponentModel.ISupportInitialize)(this.gridCondition)).EndInit();
            ((System.ComponentModel.ISupportInitialize)(this.gridReward)).EndInit();
            this.statusStrip1.ResumeLayout(false);
            this.statusStrip1.PerformLayout();
            this.menuStrip1.ResumeLayout(false);
            this.menuStrip1.PerformLayout();
            this.mnuTrigger.ResumeLayout(false);
            this.mnuFile.ResumeLayout(false);
            this.mnuBlock.ResumeLayout(false);
            this.ResumeLayout(false);
            this.PerformLayout();

    }

    #endregion

    private System.Windows.Forms.SplitContainer splitContainer1;
    private TreeLE treeView1;
    private System.Windows.Forms.ToolStripMenuItem testToolStripMenuItem;
    private System.Windows.Forms.MenuStrip menuStrip1;
    private System.Windows.Forms.ToolStripMenuItem testToolStripMenuItem1;
    private System.Windows.Forms.ToolStripMenuItem newToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem openToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem saveToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem saveAsToolStripMenuItem;
    private System.Windows.Forms.ContextMenuStrip mnuTrigger;
    private System.Windows.Forms.ToolStripMenuItem copyTriggerToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem opt_mnuTrigger_AddCondition;
    private System.Windows.Forms.ToolStripMenuItem opt_mnuTrigger_AddReward;
    private System.Windows.Forms.ToolStripMenuItem opt_mnuTrigger_up;
    private System.Windows.Forms.ToolStripMenuItem opt_mnuTrigger_down;
    private System.Windows.Forms.ToolStripMenuItem editToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem viewToolStripMenuItem;
    private System.Windows.Forms.ContextMenuStrip mnuFile;
    private System.Windows.Forms.ToolStripMenuItem opt_mnuFile_AddBlock;
    private System.Windows.Forms.DataGridView gridCondition;
    private System.Windows.Forms.SplitContainer gridSplitter;
    private System.Windows.Forms.DataGridView gridReward;
    private System.Windows.Forms.ToolStripMenuItem cutToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem copyToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem pasteToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem clearToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem selectAllToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem insertMultipleRowsToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem removeMultipleRosToolStripMenuItem;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator1;
    private System.Windows.Forms.ToolStripMenuItem autosizeColumnsToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem searchTriggerToolStripMenuItem;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator2;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator3;
    private System.Windows.Forms.ToolStripMenuItem exitToolStripMenuItem;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator4;
    private System.Windows.Forms.ToolStripMenuItem aboutToolStripMenuItem;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator7;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator6;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator5;
    private System.Windows.Forms.ToolStripMenuItem checkNextToolStripMenuItem;
    private System.Windows.Forms.ContextMenuStrip mnuBlock;
    private System.Windows.Forms.ToolStripMenuItem opt_mnuBlock_AddTriggers;
    private System.Windows.Forms.ToolStripMenuItem pasteTriggerToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem deleteTriggerToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem deleteBlockToolStripMenuItem;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator8;
    public System.Windows.Forms.ToolStripMenuItem undoToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem redoToolStripMenuItem;
    private System.Windows.Forms.ToolStripSeparator toolStripSeparator9;
    private System.Windows.Forms.ToolStripMenuItem toolsToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem searchDuplicateTriggersToolStripMenuItem1;
    private System.Windows.Forms.ToolStripMenuItem convertStringToHashToolStripMenuItem1;
    private System.Windows.Forms.ToolStripMenuItem dumpHashesToFileToolStripMenuItem;
    private System.Windows.Forms.ToolStripMenuItem abcToolStripMenuItem1;
    private System.Windows.Forms.StatusStrip statusStrip1;
    private System.Windows.Forms.ToolStripStatusLabel toolStripStatusLabel1;
    public System.Windows.Forms.ToolStripStatusLabel toolStripStatusLabel2;
    private System.Windows.Forms.ToolStripMenuItem copyBlockToolStripMenuItem;
  }
}

